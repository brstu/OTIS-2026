#include "Simulation.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <limits>
#include <ostream>
#include <stdexcept>
#include <string_view>

std::string ClosedLoopSimulator::modeName(SimulationMode mode) {
    return mode == SimulationMode::FixedSteps ? "A (fixed steps)"
                                               : "B (until |e| < eps)";
}

SimulationResult ClosedLoopSimulator::run(Model& plant,
                                          PIDController& controller,
                                          const SimulationRequest& request) {
    if (!std::isfinite(request.setpoint)) {
        throw std::invalid_argument("Задание w должно быть конечным числом");
    }
    if (!std::isfinite(request.epsilon) || request.epsilon <= 0.0) {
        throw std::invalid_argument("Порог epsilon должен быть > 0");
    }
    if (!std::isfinite(request.dt) || request.dt <= 0.0) {
        throw std::invalid_argument("Шаг dt должен быть > 0");
    }
    if (request.mode == SimulationMode::FixedSteps && request.steps < 0) {
        throw std::invalid_argument("Число шагов n не может быть отрицательным");
    }
    if (request.mode == SimulationMode::UntilError && request.maxSteps <= 0) {
        throw std::invalid_argument("maxSteps для режима Б должен быть > 0");
    }

    plant.reset();
    controller.reset();

    SimulationResult result;
    std::vector<SimulationSample>& samples = result.samples;

    if (const int reserveCount =
            request.mode == SimulationMode::FixedSteps
                ? std::min(request.steps, 1000000) + 1
                : std::min(request.maxSteps, 1000000) + 1;
        reserveCount > 0) {
        samples.reserve(static_cast<std::size_t>(reserveCount));
    }

    double y = 0.0;
    const int tauLimit =
        request.mode == SimulationMode::FixedSteps ? request.steps : request.maxSteps;

    for (int tau = 0; tau <= tauLimit; ++tau) {
        const double e = request.setpoint - y;

        // В режиме Б такт, на котором ошибка вошла в допуск, ещё попадает
        // в таблицу, после чего моделирование завершается.
        const bool stopHere =
            request.mode == SimulationMode::UntilError &&
            std::fabs(e) < request.epsilon;

        const double u = controller.stepError(e);
        samples.push_back(SimulationSample{tau, request.setpoint, e, u, y});

        if (stopHere) {
            result.stoppedByEpsilon = true;
            break;
        }
        if (tau < tauLimit) {
            y = plant.step(u, request.dt);
        }
    }

    result.stepsExecuted = samples.back().tau;
    result.metrics = computeMetrics(samples, request.epsilon, request.dt);
    return result;
}

QualityMetrics ClosedLoopSimulator::computeMetrics(
    const std::vector<SimulationSample>& samples, double epsilon, double dt) {
    QualityMetrics metrics;
    if (samples.empty()) {
        return metrics;
    }

    double maxY = -std::numeric_limits<double>::infinity();
    double minY = std::numeric_limits<double>::infinity();
    double iae = 0.0;
    for (const SimulationSample& sample : samples) {
        maxY = std::max(maxY, sample.output);
        minY = std::min(minY, sample.output);
        iae += std::fabs(sample.error) * dt;
    }

    const double w = samples.front().setpoint;
    if (w > 0.0) {
        metrics.overshootPercent = std::max(0.0, (maxY - w) / w * 100.0);
    } else if (w < 0.0) {
        metrics.overshootPercent = std::max(0.0, (w - minY) / (-w) * 100.0);
    } else {
        metrics.overshootPercent = std::max(0.0, maxY * 0.0);
    }

    metrics.maxOutput = maxY;
    metrics.finalOutput = samples.back().output;
    metrics.steadyError = std::fabs(w - metrics.finalOutput);
    metrics.iae = iae;
    metrics.steps = samples.back().tau;

    // Первый шаг, начиная с которого ошибка остаётся в пределах epsilon
    // до самого конца рассматриваемого интервала.
    int lastBad = -1;
    for (std::size_t i = 0; i < samples.size(); ++i) {
        if (std::fabs(samples[i].error) > epsilon) {
            lastBad = static_cast<int>(i);
        }
    }
    const int lastIndex = static_cast<int>(samples.size()) - 1;
    metrics.settled = lastBad < lastIndex;
    if (metrics.settled) {
        metrics.settlingStep = lastBad + 1;
    } else {
        metrics.settlingStep = samples.back().tau;
    }
    metrics.settlingTime = static_cast<double>(metrics.settlingStep) * dt;
    return metrics;
}

void SimulationResult::printTable(std::ostream& os) const {
    os << std::fixed << std::setprecision(4);
    os << "  tau |        w |    e(tau) |    u(tau) |    y(tau)\n";
    os << "------+----------+-----------+-----------+-----------\n";
    for (const SimulationSample& s : samples) {
        os << std::setw(5) << s.tau << " | " << std::setw(8) << s.setpoint
           << " | " << std::setw(9) << s.error << " | " << std::setw(9)
           << s.control << " | " << std::setw(9) << s.output << '\n';
    }
}

std::string safeOutputPath(const std::string& raw) {
    // Символы разрешённого набора перечисляются константами: очищенная
    // строка не содержит непосредственно введённых пользователем байтов.
    static constexpr std::string_view kAllowed =
        R"(abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789._-/\:)";
    std::string path;
    path.reserve(raw.size());
    for (const char c : raw) {
        if (kAllowed.find(c) != std::string_view::npos) {
            path.push_back(c);
        }
    }
    if (path.empty() || path == "." || path == ".." ||
        path.find("..") != std::string::npos) {
        throw SimulationError(
            "Недопустимый путь к файлу: разрешены латиница, цифры, точка, "
            "дефис, подчёркивание, разделители каталогов и двоеточие");
    }
    return path;
}

void SimulationResult::writeCsv(const std::string& path) const {
    const std::string safePath = safeOutputPath(path);
    std::ofstream out(safePath);
    if (!out) {
        throw SimulationError("Не удалось открыть CSV-файл для записи: " +
                              safePath);
    }
    out << "t;w;e;u;y\n";
    out << std::fixed << std::setprecision(6);
    for (const SimulationSample& s : samples) {
        out << s.tau << ';' << s.setpoint << ';' << s.error << ';'
            << s.control << ';' << s.output << '\n';
    }
    if (!out) {
        throw SimulationError("Ошибка записи CSV-файла: " + safePath);
    }
}
