#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include "AutoTuner.h"
#include "Model.h"
#include "Model1_1.h"
#include "Model2_5.h"
#include "Model3_9.h"
#include "PIDController.h"
#include "Simulation.h"
#include "StabilityAnalyzer.h"

/**
 * @file main.cpp
 * @brief Главная программа ЛР3: ПИД-регулятор для моделей варианта 11
 *        (Model 1.1, Model 2.5, Model 3.9), два режима симуляции,
 *        автоматическая настройка коэффициентов и экспорт результатов.
 *
 * Программа поддерживает два сценария запуска:
 *   - без аргументов - интерактивный режим (выбор объекта, настройки,
 *     задания w и режима А/Б);
 *   - `--demo` - автоматический демонстрационный прогон по всем трём
 *     моделям и двум значениям задания с сохранением CSV-таблиц,
 *     трассировок настройки и сводки `results/summary.csv`.
 */

namespace fs = std::filesystem;

namespace {

constexpr double kDt = 1.0;             ///< Шаг квантования и интегрирования.
constexpr double kUMin = -100.0;        ///< Минимальное управление.
constexpr double kUMax = 100.0;         ///< Максимальное управление.
constexpr int kTuneHorizon = 200;       ///< Горизонт при автонастройке.
constexpr double kTuneEpsilon = 0.05;   ///< Допуск при автонастройке.
constexpr int kDemoSteps = 50;          ///< Шагов в демо-режиме А.

/// Сценарий демонстрационного прогона.
struct DemoScenario {
    std::string slug;       ///< Краткое имя для имён файлов.
    std::string title;      ///< Заголовок для консоли.
    int plantChoice;        ///< Номер объекта (1..3).
    double nominalW;        ///< Задание, для которого настраивается регулятор.
    double alternateW;      ///< Второе задание (проверка робастности).
};

/// Список демонстрационных сценариев (вариант 11).
std::vector<DemoScenario> demoScenarios() {
    return {
        {"model_1_1", "Model 1.1 (линейная инерционная модель)", 1, 10.0, 20.0},
        {"model_2_5", "Model 2.5 (нелинейность «сухое трение»)", 2, 6.0, 4.0},
        {"model_3_9", "Model 3.9 (дифференциальное уравнение, tanh)", 3, 10.0, 15.0},
    };
}

/// Создать объект управления по номеру варианта (1 - 1.1, 2 - 2.5, 3 - 3.9).
std::unique_ptr<Model> createPlant(int choice) {
    switch (choice) {
        case 1:
            return std::make_unique<Model1_1>(0.8, 1.0);
        case 2:
            return std::make_unique<Model2_5>(0.85, 1.2);
        case 3:
            return std::make_unique<Model3_9>(1.0);
        default:
            throw std::invalid_argument("Неизвестный номер объекта управления");
    }
}

/// Предельное статическое значение выхода для объекта (для 2.5 равно b/(1-a)).
double maxReachableSetpoint(int choice) {
    if (choice == 2) {
        return 1.2 / (1.0 - 0.85);  // 8.0
    }
    return std::numeric_limits<double>::infinity();
}

/// Создать каталог (если его ещё нет).
void ensureDirectory(const std::string& path) {
    std::error_code ec;
    fs::create_directories(path, ec);
    if (ec) {
        throw SimulationError("Не удалось создать каталог " + path + ": " +
                              ec.message());
    }
}

/// Число для имени файла: 10.0 -> "10", 4.5 -> "4p5".
std::string valueTag(double value) {
    std::ostringstream os;
    os << std::fixed << std::setprecision(2) << value;
    std::string s = os.str();
    while (!s.empty() && s.back() == '0') {
        s.pop_back();
    }
    if (!s.empty() && s.back() == '.') {
        s.pop_back();
    }
    for (char& c : s) {
        if (c == '.') {
            c = 'p';
        }
    }
    return s;
}

/// Русское название критерия для консоли.
std::string criterionTitleRu(TuningCriterion criterion) {
    switch (criterion) {
        case TuningCriterion::Fast:
            return "Fast (быстродействие)";
        case TuningCriterion::Accurate:
            return "Accurate (точность)";
        case TuningCriterion::Smooth:
            return "Smooth (минимум перерегулирования)";
        case TuningCriterion::Balanced:
        default:
            return "Balanced (сбалансированный)";
    }
}

/// Отображаемое имя этапа настройки: только константные литералы.
const char* stageDisplayName(std::string_view stage) {
    if (stage == "P: Kp") {
        return "P: Kp";
    }
    if (stage == "PI: Ki") {
        return "PI: Ki";
    }
    if (stage == "PI: Kp refine") {
        return "PI: Kp refine";
    }
    if (stage == "PI: Ki refine") {
        return "PI: Ki refine";
    }
    if (stage == "PID: Kd") {
        return "PID: Kd";
    }
    return "?";
}

/// Печать таблицы лучших результатов по этапам последовательного подбора.
void printTuningStages(const TuningResult& result) {
    std::cout << "  Автонастройка (" << criterionTitleRu(result.criterion)
              << "), проверено вариантов: " << result.evaluations << "\n";
    std::cout << "  " << std::left << std::setw(18) << "Этап" << std::right
              << std::setw(8) << "Kp" << std::setw(8) << "Ki" << std::setw(8)
              << "Kd" << std::setw(9) << "over,%" << std::setw(8) << "t_pp"
              << std::setw(10) << "|e_N|" << std::setw(10) << "IAE"
              << std::setw(11) << "J" << '\n';
    std::cout << "  " << std::string(88, '-') << '\n';
    std::cout << std::fixed << std::setprecision(4);
    for (const TuningStage& stage : result.stages) {
        std::cout << "  " << std::left << std::setw(18)
                  << stageDisplayName(stage.stage) << std::right << std::setw(8) << stage.kp << std::setw(8)
                  << stage.ki << std::setw(8) << stage.kd << std::setw(9)
                  << stage.metrics.overshootPercent << std::setw(8)
                  << stage.metrics.settlingStep << std::setw(10)
                  << stage.metrics.steadyError << std::setw(10)
                  << stage.metrics.iae << std::setw(11) << stage.cost << '\n';
    }
    std::cout << std::defaultfloat;
}

/// Сохранить полную трассировку перебора коэффициентов в CSV.
void writeTuningTrace(const std::string& path, const TuningResult& result) {
    const std::string safePath = safeOutputPath(path);
    std::ofstream out(safePath);
    if (!out) {
        throw SimulationError("Не удалось открыть файл трассировки: " +
                              safePath);
    }
    out << "stage_index;stage;kp;ki;kd;value;overshoot_percent;settling_step;"
           "settling_time;steady_error;iae;settled;cost;best_in_stage\n";
    out << std::fixed << std::setprecision(6);
    for (const TuningCandidate& c : result.candidates) {
        out << c.stageIndex << ';' << stageDisplayName(c.stage) << ';' << c.kp
            << ';' << c.ki
            << ';' << c.kd << ';' << c.value << ';'
            << c.metrics.overshootPercent << ';' << c.metrics.settlingStep
            << ';' << c.metrics.settlingTime << ';' << c.metrics.steadyError
            << ';' << c.metrics.iae << ';' << (c.metrics.settled ? 1 : 0)
            << ';' << c.cost << ';' << (c.bestInStage ? 1 : 0) << '\n';
    }
}

/// Печать краткой сводки по результату симуляции.
void printMetricsBrief(const SimulationResult& result, int modeBSteps = -1) {
    const QualityMetrics& m = result.metrics;
    std::cout << std::fixed << std::setprecision(4);
    std::cout << "  Перерегулирование: " << m.overshootPercent << " %\n";
    std::cout << "  Время переходного процесса (|e| <= eps): "
              << m.settlingStep << " шагов (" << m.settlingTime << " ед. t)\n";
    std::cout << "  Конечная ошибка |w - y|: " << m.steadyError << "\n";
    std::cout << "  IAE = " << m.iae << "; y_max = " << m.maxOutput
              << "; y_кон = " << m.finalOutput << "\n";
    if (modeBSteps >= 0) {
        std::cout << "  Режим Б: |e| < eps достигнуто за " << modeBSteps
                  << " шагов\n";
    }
    std::cout << std::defaultfloat;
}

// ---------------------------------------------------------------------------
// Автоматический демонстрационный прогон (--demo)
// ---------------------------------------------------------------------------

void runDemo() {
    ensureDirectory("results");

    std::ofstream summary("results/summary.csv");
    if (!summary) {
        throw SimulationError("Не удалось открыть results/summary.csv");
    }
    summary << "slug;plant;setpoint;tuned_setpoint;criterion;kp;ki;kd;steps;"
               "settling_step;settling_time;overshoot_percent;steady_error;"
               "iae;max_output;final_output;settled;mode_b_steps;"
               "mode_b_reached\n";

    for (const DemoScenario& scenario : demoScenarios()) {
        std::unique_ptr<Model> plant = createPlant(scenario.plantChoice);

        TuningConfig tuneConfig;
        tuneConfig.dt = kDt;
        tuneConfig.uMin = kUMin;
        tuneConfig.uMax = kUMax;
        tuneConfig.horizon = kTuneHorizon;
        tuneConfig.epsilon = kTuneEpsilon;
        tuneConfig.criterion = TuningCriterion::Balanced;

        const TuningResult tuning =
            AutoTuner::tune(*plant, scenario.nominalW, tuneConfig);
        writeTuningTrace("results/tuning_" + scenario.slug + ".csv", tuning);

        std::cout << "\n=== " << scenario.title << " ===\n";
        std::cout << "Уравнение: " << plant->equation() << "\n";
        std::cout << "Настройка для w = " << scenario.nominalW << "\n";
        printTuningStages(tuning);

        for (double w : {scenario.nominalW, scenario.alternateW}) {
            PIDController controller(tuning.kp, tuning.ki, tuning.kd, kDt,
                                     kUMin, kUMax);

            SimulationRequest requestA;
            requestA.setpoint = w;
            requestA.mode = SimulationMode::FixedSteps;
            requestA.steps = kDemoSteps;
            requestA.epsilon = kTuneEpsilon;
            requestA.maxSteps = kDemoSteps;
            requestA.dt = kDt;
            const SimulationResult resultA =
                ClosedLoopSimulator::run(*plant, controller, requestA);

            const std::string csvPath =
                "results/" + scenario.slug + "_w" + valueTag(w) + ".csv";
            resultA.writeCsv(csvPath);

            // Режим Б с теми же коэффициентами: фиксируем, за сколько
            // шагов ошибка вошла в допуск.
            PIDController controllerB(tuning.kp, tuning.ki, tuning.kd, kDt,
                                      kUMin, kUMax);
            SimulationRequest requestB;
            requestB.setpoint = w;
            requestB.mode = SimulationMode::UntilError;
            requestB.epsilon = kTuneEpsilon;
            requestB.maxSteps = 10000;
            requestB.dt = kDt;
            const SimulationResult resultB =
                ClosedLoopSimulator::run(*plant, controllerB, requestB);

            const QualityMetrics& m = resultA.metrics;
            summary << scenario.slug << ';' << plant->name() << ';' << w << ';'
                    << scenario.nominalW << ';'
                    << AutoTuner::criterionName(tuning.criterion) << ';'
                    << tuning.kp << ';' << tuning.ki << ';' << tuning.kd << ';'
                    << resultA.stepsExecuted << ';' << m.settlingStep << ';'
                    << m.settlingTime << ';' << m.overshootPercent << ';'
                    << m.steadyError << ';' << m.iae << ';' << m.maxOutput
                    << ';' << m.finalOutput << ';' << (m.settled ? 1 : 0)
                    << ';'
                    << (resultB.stoppedByEpsilon ? resultB.stepsExecuted : -1)
                    << ';' << (resultB.stoppedByEpsilon ? 1 : 0) << '\n';

            std::cout << "\n  w = " << w << " (режим А, " << kDemoSteps
                      << " шагов; данные: " << csvPath << ")\n";
            printMetricsBrief(resultA, resultB.stoppedByEpsilon
                                            ? resultB.stepsExecuted
                                            : -1);
        }
    }
    summary.close();

    // Сравнение критериев автоматической настройки на Model 1.1 (w = 10).
    std::ofstream criteria("results/criteria_model_1_1.csv");
    if (!criteria) {
        throw SimulationError("Не удалось открыть results/criteria_model_1_1.csv");
    }
    criteria << "criterion;kp;ki;kd;overshoot_percent;settling_step;steady_error;"
                "iae;settled;cost;evaluations\n";
    std::cout << "\n=== Сравнение критериев автонастройки (Model 1.1, w = 10) ===\n";
    std::cout << "  " << std::left << std::setw(12) << "Критерий" << std::right
              << std::setw(8) << "Kp" << std::setw(8) << "Ki" << std::setw(8)
              << "Kd" << std::setw(9) << "over,%" << std::setw(8) << "t_pp"
              << std::setw(10) << "|e_N|" << std::setw(10) << "IAE" << '\n';
    std::cout << "  " << std::string(78, '-') << '\n';
    for (TuningCriterion criterion :
         {TuningCriterion::Balanced, TuningCriterion::Fast,
          TuningCriterion::Accurate, TuningCriterion::Smooth}) {
        std::unique_ptr<Model> plant = createPlant(1);
        TuningConfig cfg;
        cfg.criterion = criterion;
        cfg.horizon = kTuneHorizon;
        cfg.epsilon = kTuneEpsilon;
        cfg.dt = kDt;
        cfg.uMin = kUMin;
        cfg.uMax = kUMax;
        const TuningResult r = AutoTuner::tune(*plant, 10.0, cfg);
        criteria << AutoTuner::criterionName(criterion) << ';' << r.kp << ';'
                 << r.ki << ';' << r.kd << ';'
                 << r.metrics.overshootPercent << ';' << r.metrics.settlingStep
                 << ';' << r.metrics.steadyError << ';' << r.metrics.iae << ';'
                 << (r.metrics.settled ? 1 : 0) << ';' << r.bestCost << ';'
                 << r.evaluations << '\n';
        std::cout << std::fixed << std::setprecision(4) << "  " << std::left
                  << std::setw(12) << AutoTuner::criterionName(criterion)
                  << std::right << std::setw(8) << r.kp << std::setw(8) << r.ki
                  << std::setw(8) << r.kd << std::setw(9)
                  << r.metrics.overshootPercent << std::setw(8)
                  << r.metrics.settlingStep << std::setw(10)
                  << r.metrics.steadyError << std::setw(10) << r.metrics.iae
                  << '\n';
        std::cout << std::defaultfloat;
    }
    criteria.close();

    std::cout << "\nДемо-прогон завершён. Файлы: results\\summary.csv, "
                 "results\\tuning_*.csv, results\\model_*.csv\n";
}

// ---------------------------------------------------------------------------
// Интерактивный режим
// ---------------------------------------------------------------------------

int readInt(const std::string& prompt, int minValue, int maxValue) {
    while (true) {
        std::cout << prompt;
        if (long long x = 0; std::cin >> x) {
            if (x >= minValue && x <= maxValue) {
                return static_cast<int>(x);
            }
        } else {
            if (std::cin.eof()) {
                throw SimulationError("Ввод завершён (EOF)");
            }
            std::cin.clear();
        }
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Некорректный ввод! Введите целое число от " << minValue
                  << " до " << maxValue << ".\n";
    }
}

double readDouble(const std::string& prompt, double minValue,
                  bool strictGreater) {
    while (true) {
        std::cout << prompt;
        if (double x = 0.0; std::cin >> x) {
            if (std::isfinite(x) &&
                (strictGreater ? x > minValue : x >= minValue)) {
                return x;
            }
        } else {
            if (std::cin.eof()) {
                throw SimulationError("Ввод завершён (EOF)");
            }
            std::cin.clear();
        }
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Некорректный ввод! Требуется конечное число "
                  << (strictGreater ? "> " : ">= ") << minValue << ".\n";
    }
}

TuningCriterion readCriterion() {
    std::cout << "Критерий автоматической настройки:\n";
    std::cout << "  1 - Balanced (компромисс)\n";
    std::cout << "  2 - Fast (быстродействие)\n";
    std::cout << "  3 - Accurate (точность)\n";
    std::cout << "  4 - Smooth (минимум перерегулирования)\n";
    const int c = readInt("Ваш выбор [1-4]: ", 1, 4);
    switch (c) {
        case 2:
            return TuningCriterion::Fast;
        case 3:
            return TuningCriterion::Accurate;
        case 4:
            return TuningCriterion::Smooth;
        case 1:
        default:
            return TuningCriterion::Balanced;
    }
}

void runInteractive() {
    std::cout << "============================================================\n";
    std::cout << " Лабораторная работа №3. Вариант 11 (ii02922)\n";
    std::cout << " Дискретный ПИД-регулятор + автоматическая настройка\n";
    std::cout << "============================================================\n";
    std::cout << "Объекты управления:\n";
    std::cout << "  1 - Model 1.1: y[t+1] = 0.8*y[t] + 1.0*u[t]\n";
    std::cout << "  2 - Model 2.5: y[t+1] = 0.85*y[t] + 1.2*sign(u)*(1-exp(-|u|))\n";
    std::cout << "  3 - Model 3.9: dy/dt = tanh(u); y[t+1] = y[t] + dt*tanh(u)\n";

    const int choice = readInt("Выберите объект [1-3]: ", 1, 3);
    std::unique_ptr<Model> plant = createPlant(choice);
    std::cout << "Выбран " << plant->name() << ": " << plant->equation() << "\n";
    std::cout << "Устойчивость: " << (plant->isStable() ? "устойчив" : "неустойчив")
              << "\n";

    double w = readDouble("Задание w (> 0): ", 0.0, true);
    const double wMax = maxReachableSetpoint(choice);
    while (w > wMax * 0.999) {
        std::cout << "Для " << plant->name() << " предельное статическое значение "
                  << "выхода равно " << wMax
                  << "; при большем w установившийся режим недостижим.\n";
        w = readDouble("Введите w (< 8): ", 0.0, true);
    }

    std::cout << "\nСпособ задания коэффициентов:\n";
    std::cout << "  1 - автоматический подбор по критерию качества\n";
    std::cout << "  2 - ввести Kp, Ki, Kd вручную\n";
    const int tuningMode = readInt("Ваш выбор [1-2]: ", 1, 2);

    double kp = 0.0;
    double ki = 0.0;
    double kd = 0.0;

    if (tuningMode == 1) {
        const TuningCriterion criterion = readCriterion();
        TuningConfig cfg;
        cfg.criterion = criterion;
        cfg.horizon = kTuneHorizon;
        cfg.epsilon = kTuneEpsilon;
        cfg.dt = kDt;
        cfg.uMin = kUMin;
        cfg.uMax = kUMax;
        const TuningResult tuning = AutoTuner::tune(*plant, w, cfg);
        printTuningStages(tuning);
        ensureDirectory("results");
        writeTuningTrace("results/tuning_interactive.csv", tuning);
        kp = tuning.kp;
        ki = tuning.ki;
        kd = tuning.kd;
    } else {
        kp = readDouble("Kp (>= 0): ", 0.0, false);
        ki = readDouble("Ki (>= 0): ", 0.0, false);
        kd = readDouble("Kd (>= 0): ", 0.0, false);
    }

    std::cout << "\nРежим симуляции:\n";
    std::cout << "  1 - Режим А: фиксированное число шагов n\n";
    std::cout << "  2 - Режим Б: до достижения |e| < epsilon\n";
    const int modeChoice = readInt("Ваш выбор [1-2]: ", 1, 2);

    SimulationRequest request;
    request.setpoint = w;
    request.dt = kDt;
    request.epsilon = kTuneEpsilon;
    request.maxSteps = 100000;
    request.steps = kDemoSteps;

    if (modeChoice == 1) {
        request.mode = SimulationMode::FixedSteps;
        request.steps = readInt("Число шагов n (1..100000): ", 1, 100000);
    } else {
        request.mode = SimulationMode::UntilError;
        request.epsilon = readDouble("Порог epsilon (> 0): ", 0.0, true);
        request.maxSteps = 100000;
    }

    std::cout << "\nПараметры регулятора: Kp = " << kp << ", Ki = " << ki
              << ", Kd = " << kd << ", dt = " << kDt << ", u in ["
              << kUMin << "; " << kUMax << "]\n";
    std::cout << "Режим: " << ClosedLoopSimulator::modeName(request.mode) << "\n\n";

    PIDController controller(kp, ki, kd, kDt, kUMin, kUMax);
    const SimulationResult result =
        ClosedLoopSimulator::run(*plant, controller, request);

    result.printTable(std::cout);
    ensureDirectory("results");
    result.writeCsv("results/pid_result.csv");

    std::cout << '\n';
    if (request.mode == SimulationMode::UntilError) {
        if (result.stoppedByEpsilon) {
            std::cout << "Установившийся режим достигнут: |e| < "
                      << request.epsilon << " за " << result.stepsExecuted
                      << " шагов.\n";
        } else {
            std::cout << "ВНИМАНИЕ: |e| < " << request.epsilon
                      << " не достигнуто за " << request.maxSteps
                      << " шагов (предел моделирования).\n";
        }
    }
    printMetricsBrief(result);
    std::cout << "Данные сохранены: results\\pid_result.csv\n";
}

void printUsage() {
    std::cout << "Использование:\n"
              << "  otis_lab3_ii02922          - интерактивный режим\n"
              << "  otis_lab3_ii02922 --demo   - автоматический демо-прогон\n"
              << "  otis_lab3_ii02922 --help   - эта справка\n";
}

}  // namespace

int main(int argc, char** argv) {
    try {
        if (argc > 1) {
            const std::string arg = argv[1];
            if (arg == "--help" || arg == "-h") {
                printUsage();
                return 0;
            }
            if (arg == "--demo" || arg == "--all") {
                runDemo();
                return 0;
            }
            std::cerr << "Неизвестный аргумент командной строки.\n";
            printUsage();
            return 1;
        }
        runInteractive();
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "\nОшибка: " << e.what() << "\n";
        return 1;
    }
}
