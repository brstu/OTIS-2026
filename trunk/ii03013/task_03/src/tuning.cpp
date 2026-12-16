/**
 * @file tuning.cpp
 * @brief Инженерный анализ: настройка ПИД-регулятора по Циглеру-Николсу и последовательным подбором.
 *
 * Утилита воспроизводимо выполняет все эксперименты, на которых построен отчёт
 * (doc/readme.md), и сохраняет результаты в таблицы analysis_*.csv:
 *
 *  1. поиск критического коэффициента Ku и критического периода Tu П-регулятора;
 *  2. пробы П-регулятора при разных Kp;
 *  3. коэффициенты по таблице Циглера-Никольса (П, ПИ, ПИД);
 *  4. последовательное уточнение (шаги А, Б, В);
 *  5. переходные процессы для разных заданных температур;
 *  6. переключение объекта управления (модели 1.10, 2.2, 3.4);
 *  7. влияние ограничения исполнительного устройства;
 *  8. режим Б для разных значений epsilon.
 *
 * Графики по этим таблицам строит src/plot_analysis.py.
 */
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "ControlLoop.h"
#include "Metrics.h"
#include "PidController.h"
#include "Plant.h"

namespace {

constexpr double kDt = 0.1;

// Объект для настройки: модель 1.10 как "температура печи" с запаздыванием.
// Статический коэффициент усиления (b1 + b2)/(1 - a1) = 1, постоянная времени ~0.95 с.
constexpr double kA1 = 0.9;
constexpr double kB1 = 0.02;
constexpr double kB2 = 0.08;

/// Именованный ряд значений для таблицы.
struct Series {
    std::string label;
    std::vector<double> values;
};

/// Строка таблицы показателей качества.
struct MetricRow {
    std::string group;
    std::string label;
    PidParams pid;
    double setpoint;
    StepMetrics metrics;
};

using MetricRows = std::vector<MetricRow>;

PidParams makePid(double kp, double ki, double kd,
                  double uMin = -std::numeric_limits<double>::infinity(),
                  double uMax = std::numeric_limits<double>::infinity()) {
    PidParams p;
    p.kp = kp;
    p.ki = ki;
    p.kd = kd;
    p.dt = kDt;
    p.uMin = uMin;
    p.uMax = uMax;
    return p;
}

LoopConfig fixedSteps(std::size_t steps) {
    LoopConfig c;
    c.mode = SimulationMode::FixedSteps;
    c.steps = steps;
    c.dt = kDt;
    return c;
}

LoopResult runOn(IPlant& plant, const PidParams& pid, double setpoint, std::size_t steps) {
    PidController controller(pid);
    return runControlLoop(plant, controller, setpoint, fixedSteps(steps));
}

LoopResult simulateLinear(const PidParams& pid, double setpoint, std::size_t steps) {
    const auto plant = makeLinearPlant(kA1, kB1, kB2, kDt);
    return runOn(*plant, pid, setpoint, steps);
}

/// Записывает таблицу: первый столбец - время, остальные - ряды.
bool writeSeries(const std::string& filename, const std::vector<double>& time,
                 const std::vector<Series>& series) {
    std::ofstream file(filename);
    if (!file.is_open()) {
        return false;
    }

    file << "time";
    for (const Series& s : series) {
        file << ',' << s.label;
    }
    file << '\n' << std::fixed << std::setprecision(6);

    for (std::size_t k = 0; k < time.size(); ++k) {
        file << time[k];
        for (const Series& s : series) {
            file << ',' << s.values[k];
        }
        file << '\n';
    }
    return file.good();
}

void addMetrics(MetricRows& rows, const std::string& group, const std::string& label,
                const PidParams& pid, double setpoint, const LoopResult& result) {
    rows.push_back({group, label, pid, setpoint, computeMetrics(result)});
}

// ---------------------------------------------------------------------------
// Шаг 1: критический коэффициент и период
// ---------------------------------------------------------------------------

/// Отношение размаха колебаний в двух последовательных окнах (1.0 - незатухающие колебания).
double amplitudeRatio(double kp) {
    const LoopResult r = simulateLinear(makePid(kp, 0.0, 0.0), 1.0, 800);
    if (r.size() < 800) {
        return 1.0e9;  // выход ушёл в бесконечность: контур неустойчив
    }

    auto peakToPeak = [&r](std::size_t from, std::size_t to) {
        const auto first = r.output.begin() + static_cast<std::ptrdiff_t>(from);
        const auto last = r.output.begin() + static_cast<std::ptrdiff_t>(to);
        const auto [lo, hi] = std::minmax_element(first, last);
        return *hi - *lo;
    };

    const double early = peakToPeak(400, 600);
    const double late = peakToPeak(600, 800);
    return early < 1.0e-9 ? 0.0 : late / early;
}

/// Критический коэффициент Ku: граница, где колебания перестают затухать (метод бисекции).
double findUltimateGain() {
    constexpr double kGrowthThreshold = 0.999;

    double lo = 0.0;
    double hi = 1.0;
    while (amplitudeRatio(hi) < kGrowthThreshold && hi < 1.0e4) {
        lo = hi;
        hi *= 2.0;
    }
    for (int i = 0; i < 60; ++i) {
        const double mid = 0.5 * (lo + hi);
        if (amplitudeRatio(mid) < kGrowthThreshold) {
            lo = mid;
        } else {
            hi = mid;
        }
    }
    return 0.5 * (lo + hi);
}

/// Критический период Tu: среднее расстояние между переходами выхода через своё среднее вверх.
double findUltimatePeriod(double ku) {
    const LoopResult r = simulateLinear(makePid(ku, 0.0, 0.0), 1.0, 800);
    if (r.size() < 800) {
        return std::numeric_limits<double>::quiet_NaN();
    }

    constexpr std::size_t kFrom = 400;
    double mean = 0.0;
    for (std::size_t k = kFrom; k < r.size(); ++k) {
        mean += r.output[k];
    }
    mean /= static_cast<double>(r.size() - kFrom);

    std::vector<double> crossings;
    for (std::size_t k = kFrom; k + 1 < r.size(); ++k) {
        const double a = r.output[k] - mean;
        const double b = r.output[k + 1] - mean;
        if (a < 0.0 && b >= 0.0) {
            crossings.push_back(static_cast<double>(k) + (-a) / (b - a));
        }
    }
    if (crossings.size() < 2) {
        return std::numeric_limits<double>::quiet_NaN();
    }

    const double steps = (crossings.back() - crossings.front()) / static_cast<double>(crossings.size() - 1);
    return steps * kDt;
}

// ---------------------------------------------------------------------------
// Эксперименты
// ---------------------------------------------------------------------------

void experimentProportionalTrials(double ku) {
    const std::vector<double> gains = {2.0, 4.0, 6.0, 8.0, ku, 10.0};
    constexpr std::size_t kSteps = 120;

    std::vector<Series> series;
    std::vector<double> time;
    for (double kp : gains) {
        const LoopResult r = simulateLinear(makePid(kp, 0.0, 0.0), 1.0, kSteps);
        if (time.empty()) {
            time = r.time;
        }
        std::ostringstream label;
        label << "Kp=" << std::fixed << std::setprecision(2) << kp;
        series.push_back({label.str(), r.output});
    }
    writeSeries("analysis_ptrials.csv", time, series);
}

struct Candidate {
    std::string label;
    PidParams pid;
};

void experimentCandidates(MetricRows& rows, const std::string& file, const std::string& group,
                          const std::vector<Candidate>& candidates, std::size_t steps) {
    std::vector<Series> series;
    std::vector<double> time;
    for (const Candidate& c : candidates) {
        const LoopResult r = simulateLinear(c.pid, 1.0, steps);
        if (time.empty()) {
            time = r.time;
        }
        series.push_back({c.label, r.output});
        addMetrics(rows, group, c.label, c.pid, 1.0, r);
    }
    writeSeries(file, time, series);
}

void experimentSetpoints(MetricRows& rows, const PidParams& pid) {
    const std::vector<double> setpoints = {20.0, 50.0, 80.0};
    constexpr std::size_t kSteps = 150;

    std::vector<Series> outputs;
    std::vector<Series> controls;
    std::vector<double> time;
    for (double w : setpoints) {
        const LoopResult r = simulateLinear(pid, w, kSteps);
        if (time.empty()) {
            time = r.time;
        }
        const std::string tag = "w=" + std::to_string(static_cast<int>(w));
        outputs.push_back({"y_" + tag, r.output});
        controls.push_back({"u_" + tag, r.control});
        addMetrics(rows, "setpoints", "w=" + std::to_string(static_cast<int>(w)), pid, w, r);
    }
    outputs.insert(outputs.end(), controls.begin(), controls.end());
    writeSeries("analysis_setpoints.csv", time, outputs);
}

void experimentPlants(MetricRows& rows, double uMin, double uMax) {
    constexpr double kSetpoint = 50.0;
    constexpr std::size_t kSteps = 150;

    struct Case {
        std::string label;
        std::unique_ptr<IPlant> plant;
        PidParams pid;
    };

    std::vector<Case> cases;
    cases.push_back({"Model 1.10 (PID)", makeLinearPlant(kA1, kB1, kB2, kDt),
                     makePid(2.5, 2.5, 0.2, uMin, uMax)});
    cases.push_back({"Model 2.2 (PI)", makeSaturationPlant(0.9, 0.1, 0.0, 100.0, kDt),
                     makePid(2.0, 2.0, 0.0, uMin, uMax)});
    cases.push_back({"Model 3.4 (PID)", makeDifferentialPlant(0.02, kDt),
                     makePid(2.0, 2.0, 0.2, uMin, uMax)});

    std::vector<Series> outputs;
    std::vector<Series> controls;
    std::vector<double> time;
    for (Case& c : cases) {
        const LoopResult r = runOn(*c.plant, c.pid, kSetpoint, kSteps);
        if (time.empty()) {
            time = r.time;
        }
        outputs.push_back({"y " + c.label, r.output});
        controls.push_back({"u " + c.label, r.control});
        addMetrics(rows, "plants", c.label, c.pid, kSetpoint, r);
    }
    outputs.insert(outputs.end(), controls.begin(), controls.end());
    writeSeries("analysis_plants.csv", time, outputs);
}

void experimentActuatorLimit(MetricRows& rows, const PidParams& limited, const PidParams& unlimited) {
    constexpr double kSetpoint = 80.0;
    constexpr std::size_t kSteps = 100;

    const LoopResult a = simulateLinear(limited, kSetpoint, kSteps);
    const LoopResult b = simulateLinear(unlimited, kSetpoint, kSteps);

    writeSeries("analysis_limit.csv", a.time,
                {{"y limited 0..100", a.output}, {"u limited 0..100", a.control},
                 {"y unlimited", b.output}, {"u unlimited", b.control}});
    addMetrics(rows, "limit", "actuator 0..100", limited, kSetpoint, a);
    addMetrics(rows, "limit", "no limit", unlimited, kSetpoint, b);
}

void experimentModeB(const PidParams& pid) {
    std::ofstream file("analysis_mode_b.csv");
    file << "epsilon,steps,time,final_error,settled\n" << std::fixed << std::setprecision(6);

    for (double epsilon : {0.5, 0.05, 0.005}) {
        const auto plant = makeLinearPlant(kA1, kB1, kB2, kDt);
        PidController controller(pid);

        LoopConfig config;
        config.mode = SimulationMode::UntilSteadyState;
        config.epsilon = epsilon;
        config.maxSteps = 5000;
        config.dt = kDt;

        const LoopResult r = runControlLoop(*plant, controller, 50.0, config);
        file << epsilon << ',' << r.size() << ',' << r.time.back() << ','
             << std::fabs(r.error.back()) << ',' << (r.settled ? 1 : 0) << '\n';
        std::cout << "  mode B  epsilon=" << epsilon << "  steps=" << r.size()
                  << "  time=" << r.time.back() << " s  settled=" << (r.settled ? "yes" : "no") << '\n';
    }
}

void writeMetricsTable(const MetricRows& rows) {
    std::ofstream file("analysis_metrics.csv");
    file << "group,label,kp,ki,kd,setpoint,overshoot_percent,rise_time,settling_time,steady_state_error\n"
         << std::fixed << std::setprecision(4);

    std::cout << '\n' << std::left << std::setw(10) << "group" << std::setw(40) << "label"
              << std::right << std::setw(8) << "Kp" << std::setw(8) << "Ki" << std::setw(8) << "Kd"
              << std::setw(10) << "overshoot" << std::setw(8) << "rise" << std::setw(9) << "settle"
              << std::setw(10) << "ess" << '\n';

    for (const MetricRow& row : rows) {
        const StepMetrics& m = row.metrics;
        file << row.group << ',' << row.label << ',' << row.pid.kp << ',' << row.pid.ki << ','
             << row.pid.kd << ',' << row.setpoint << ',' << m.overshootPercent << ','
             << m.riseTime << ',' << m.settlingTime << ',' << m.steadyStateError << '\n';

        std::cout << std::left << std::setw(10) << row.group << std::setw(40) << row.label
                  << std::right << std::fixed << std::setprecision(3)
                  << std::setw(8) << row.pid.kp << std::setw(8) << row.pid.ki << std::setw(8) << row.pid.kd
                  << std::setprecision(1) << std::setw(9) << m.overshootPercent << '%'
                  << std::setprecision(2) << std::setw(8) << m.riseTime << std::setw(9) << m.settlingTime
                  << std::setprecision(4) << std::setw(10) << m.steadyStateError << '\n';
    }
}

}  // namespace

int main() {
    std::cout << "=== Task 03: PID tuning analysis (plant: Model 1.10, a1=" << kA1
              << ", b1=" << kB1 << ", b2=" << kB2 << ", dt=" << kDt << ") ===\n\n";

    // 1. Критический коэффициент и период
    const double ku = findUltimateGain();
    const double tu = findUltimatePeriod(ku);
    std::cout << std::fixed << std::setprecision(4)
              << "Step 1. Ultimate gain  Ku = " << ku << "\n"
              << "        Ultimate period Tu = " << tu << " s (" << tu / kDt << " steps)\n\n";

    // 2. Пробы П-регулятора
    experimentProportionalTrials(ku);
    for (double kp : {2.0, 4.0, 6.0, 8.0, ku, 10.0}) {
        std::cout << "  P trial Kp=" << std::setw(7) << kp
                  << "  amplitude ratio=" << std::setw(12) << amplitudeRatio(kp) << '\n';
    }

    // 3. Таблица Циглера-Николса
    const PidParams znP = makePid(0.5 * ku, 0.0, 0.0);
    const PidParams znPI = PidController::fromClassical(0.45 * ku, tu / 1.2, 0.0, kDt);
    const PidParams znPID = PidController::fromClassical(0.6 * ku, tu / 2.0, tu / 8.0, kDt);
    MetricRows rows;
    experimentCandidates(rows, "analysis_zn.csv", "zn",
                         {{"ZN P", znP}, {"ZN PI", znPI}, {"ZN PID", znPID}}, 120);

    // 4. Последовательное уточнение
    const PidParams stepA = makePid(2.5, 0.0, 0.0);
    const PidParams stepB = makePid(2.5, 2.5, 0.0);
    const PidParams stepC = makePid(2.5, 2.5, 0.2);
    experimentCandidates(rows, "analysis_refine.csv", "refine",
                         {{"ZN PID", znPID}, {"Step A: P", stepA}, {"Step B: PI", stepB},
                          {"Step C: PID", stepC}}, 120);

    // 5-8. Итоговый регулятор: уставки, объекты, ограничение, режим Б
    const PidParams finalPid = makePid(2.5, 2.5, 0.2, 0.0, 100.0);
    experimentSetpoints(rows, finalPid);
    experimentPlants(rows, 0.0, 100.0);
    experimentActuatorLimit(rows, finalPid, makePid(2.5, 2.5, 0.2));

    std::cout << "\nMode B (until |e| <= epsilon), setpoint 50:\n";
    experimentModeB(finalPid);

    writeMetricsTable(rows);
    std::cout << "\nTables saved to analysis_*.csv\n";
    return 0;
}
