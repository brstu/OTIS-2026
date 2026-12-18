#include "AutoTuner.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <string_view>

#include "PIDController.h"

namespace {

/// Веса критериальной функции для конкретного профиля настройки.
struct CriterionWeights {
    double iae;
    double settle;
    double steady;
    double overshoot;
    double overshootLimit;
};

CriterionWeights weightsFor(TuningCriterion criterion) {
    switch (criterion) {
        case TuningCriterion::Fast:
            return CriterionWeights{0.5, 3.0, 10.0, 1.0, 15.0};
        case TuningCriterion::Accurate:
            return CriterionWeights{3.0, 0.5, 50.0, 5.0, 5.0};
        case TuningCriterion::Smooth:
            return CriterionWeights{1.0, 1.0, 20.0, 8.0, 2.0};
        case TuningCriterion::Balanced:
        default:
            return CriterionWeights{1.0, 1.0, 20.0, 5.0, 10.0};
    }
}

double round4(double value) {
    return std::round(value * 10000.0) / 10000.0;
}

/// Логарифмически равномерная сетка из count точек от a до b.
std::vector<double> logSpace(double a, double b, int count) {
    std::vector<double> values;
    values.reserve(static_cast<std::size_t>(count));
    for (int i = 0; i < count; ++i) {
        const double t = count > 1 ? static_cast<double>(i) / (count - 1) : 0.0;
        values.push_back(a * std::pow(b / a, t));
    }
    return values;
}

void addUnique(std::vector<double>& values, double value) {
    value = round4(value);
    for (double existing : values) {
        if (std::fabs(existing - value) < 1e-9) {
            return;
        }
    }
    values.push_back(value);
}

std::vector<double> kpGrid() {
    std::vector<double> grid;
    for (double x : logSpace(0.01, 2.0, 25)) {
        addUnique(grid, x);
    }
    for (double x : {0.01, 0.02, 0.03, 0.05, 0.07, 0.1, 0.15, 0.2, 0.3,
                     0.4, 0.5, 0.6, 0.7, 0.8, 1.0, 1.2, 1.5, 2.0}) {
        addUnique(grid, x);
    }
    std::sort(grid.begin(), grid.end());
    return grid;
}

std::vector<double> kiGrid() {
    std::vector<double> grid;
    addUnique(grid, 0.0);
    for (double x : logSpace(0.002, 1.0, 25)) {
        addUnique(grid, x);
    }
    for (double x : {0.005, 0.01, 0.02, 0.03, 0.05, 0.07, 0.1, 0.15, 0.2,
                     0.3, 0.5, 0.7, 1.0}) {
        addUnique(grid, x);
    }
    std::sort(grid.begin(), grid.end());
    return grid;
}

std::vector<double> kdGrid() {
    std::vector<double> grid;
    addUnique(grid, 0.0);
    for (double x : logSpace(0.002, 1.0, 22)) {
        addUnique(grid, x);
    }
    for (double x : {0.005, 0.01, 0.02, 0.03, 0.05, 0.07, 0.1, 0.2, 0.3,
                     0.5, 0.7, 1.0}) {
        addUnique(grid, x);
    }
    std::sort(grid.begin(), grid.end());
    return grid;
}

/// Пошаговый перебор коэффициентов ПИД-регулятора по этапам.
struct StageScanner {
    const TuningConfig& config;  ///< Параметры настройки.
    Model& plant;                ///< Объект управления.
    double setpoint = 0.0;       ///< Задание @f$w@f$.
    TuningResult& result;        ///< Накапливаемый результат настройки.
    double kp = 0.0;             ///< Текущее значение @f$K_p@f$.
    double ki = 0.0;             ///< Текущее значение @f$K_i@f$.
    double kd = 0.0;             ///< Текущее значение @f$K_d@f$.

    /// Один этап перебора одного параметра при фиксированных остальных.
    void scan(std::string_view stageName, std::string_view parameter,
              char which, const std::vector<double>& grid) {
        const auto stageIndex = static_cast<int>(result.stages.size());
        const CriterionWeights weights = weightsFor(config.criterion);

        double bestCost = std::numeric_limits<double>::infinity();
        double bestValue = 0.0;
        double bestKp = kp;
        double bestKi = ki;
        double bestKd = kd;
        QualityMetrics bestMetrics;
        std::size_t bestCandidateIndex = 0;

        for (double value : grid) {
            double candidateKp = kp;
            double candidateKi = ki;
            double candidateKd = kd;
            if (which == 'p') {
                candidateKp = value;
            } else if (which == 'i') {
                candidateKi = value;
            } else {
                candidateKd = value;
            }

            const QualityMetrics metrics =
                AutoTuner::evaluate(plant, candidateKp, candidateKi, candidateKd,
                                    setpoint, config);
            double c = weights.iae * metrics.iae +
                       weights.settle * metrics.settlingTime +
                       weights.steady * metrics.steadyError;
            const double excessOvershoot =
                std::max(0.0, metrics.overshootPercent - weights.overshootLimit);
            c += weights.overshoot * excessOvershoot;
            if (!metrics.settled) {
                c += 1000.0;
            }
            ++result.evaluations;

            TuningCandidate candidate;
            candidate.stageIndex = stageIndex;
            candidate.stage = std::string(stageName);
            candidate.kp = candidateKp;
            candidate.ki = candidateKi;
            candidate.kd = candidateKd;
            candidate.value = value;
            candidate.metrics = metrics;
            candidate.cost = c;
            candidate.bestInStage = false;
            result.candidates.push_back(candidate);

            if (c < bestCost) {
                bestCost = c;
                bestValue = value;
                bestKp = candidateKp;
                bestKi = candidateKi;
                bestKd = candidateKd;
                bestMetrics = metrics;
                bestCandidateIndex = result.candidates.size() - 1;
            }
        }

        result.candidates[bestCandidateIndex].bestInStage = true;

        kp = bestKp;
        ki = bestKi;
        kd = bestKd;

        TuningStage stage;
        stage.stage = std::string(stageName);
        stage.parameter = std::string(parameter);
        stage.value = bestValue;
        stage.kp = kp;
        stage.ki = ki;
        stage.kd = kd;
        stage.metrics = bestMetrics;
        stage.cost = bestCost;
        result.stages.push_back(stage);
        result.metrics = bestMetrics;
        result.bestCost = bestCost;
    }
};

}  // namespace

std::string AutoTuner::criterionName(TuningCriterion criterion) {
    switch (criterion) {
        case TuningCriterion::Fast:
            return "Fast";
        case TuningCriterion::Accurate:
            return "Accurate";
        case TuningCriterion::Smooth:
            return "Smooth";
        case TuningCriterion::Balanced:
        default:
            return "Balanced";
    }
}

double AutoTuner::cost(const QualityMetrics& metrics,
                       TuningCriterion criterion) {
    const CriterionWeights weights = weightsFor(criterion);
    double c = weights.iae * metrics.iae +
               weights.settle * metrics.settlingTime +
               weights.steady * metrics.steadyError +
               weights.overshoot *
                   std::max(0.0, metrics.overshootPercent - weights.overshootLimit);
    if (!metrics.settled) {
        c += 1000.0;
    }
    return c;
}

QualityMetrics AutoTuner::evaluate(Model& plant, double kp, double ki, double kd,
                                   double setpoint, const TuningConfig& config) {
    if (config.horizon <= 0) {
        throw std::invalid_argument("Горизонт настройки horizon должен быть > 0");
    }
    if (!std::isfinite(config.epsilon) || config.epsilon <= 0.0) {
        throw std::invalid_argument("Допуск epsilon должен быть > 0");
    }
    PIDController controller(kp, ki, kd, config.dt, config.uMin, config.uMax);

    SimulationRequest request;
    request.setpoint = setpoint;
    request.mode = SimulationMode::FixedSteps;
    request.steps = config.horizon;
    request.epsilon = config.epsilon;
    request.maxSteps = config.horizon;
    request.dt = config.dt;

    const SimulationResult simulation =
        ClosedLoopSimulator::run(plant, controller, request);
    return simulation.metrics;
}

TuningResult AutoTuner::tune(Model& plant, double setpoint,
                             const TuningConfig& config) {
    if (!std::isfinite(setpoint)) {
        throw std::invalid_argument("Задание w должно быть конечным числом");
    }
    if (config.horizon <= 0) {
        throw std::invalid_argument("Горизонт настройки horizon должен быть > 0");
    }
    if (!std::isfinite(config.epsilon) || config.epsilon <= 0.0) {
        throw std::invalid_argument("Допуск epsilon должен быть > 0");
    }

    TuningResult result;
    result.criterion = config.criterion;

    StageScanner scanner{config, plant, setpoint, result};

    // Этап 1: П-регулятор (Kp).
    scanner.scan("P: Kp", "Kp", 'p', kpGrid());
    // Этап 2: ПИ-регулятор (Ki).
    scanner.scan("PI: Ki", "Ki", 'i', kiGrid());
    // Этап 3: уточнение Kp при найденном Ki.
    scanner.scan("PI: Kp refine", "Kp", 'p', kpGrid());
    // Этап 4: уточнение Ki.
    scanner.scan("PI: Ki refine", "Ki", 'i', kiGrid());
    // Этап 5: ПИД-регулятор (Kd).
    scanner.scan("PID: Kd", "Kd", 'd', kdGrid());

    result.kp = scanner.kp;
    result.ki = scanner.ki;
    result.kd = scanner.kd;
    return result;
}
