/**
 * @file main.cpp
 * @brief Interactive console entry point for OTIS Lab 3 PID control simulation.
 */

#include <cmath>
#include <cstddef>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

#include "ClosedLoopSimulator.h"
#include "ControlPlant.h"
#include "PidRegulator.h"
#include "PlantModels.h"

namespace {

struct PlantSelection {
    std::unique_ptr<ControlPlant> plant;
    double defaultDt = 1.0;
};

void clearBadInput() {
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

std::optional<int> readIntRange(std::string_view prompt, int minVal, int maxVal) {
    while (true) {
        std::cout << prompt;
        if (int val = 0; std::cin >> val) {
            if (val >= minVal && val <= maxVal) {
                return val;
            }
            std::cerr << "Please enter an integer in [" << minVal << ", " << maxVal << "].\n";
        } else {
            if (std::cin.eof()) {
                return std::nullopt;
            }
            std::cerr << "Invalid integer input. Try again.\n";
            clearBadInput();
        }
    }
}

std::optional<double> readFiniteDouble(std::string_view prompt) {
    while (true) {
        std::cout << prompt;
        if (double val = 0.0; std::cin >> val && std::isfinite(val)) {
            return val;
        }
        if (std::cin.eof()) {
            return std::nullopt;
        }
        std::cerr << "Invalid numeric input. Try again.\n";
        clearBadInput();
    }
}

std::optional<double> readPositiveDouble(std::string_view prompt) {
    while (true) {
        const auto val = readFiniteDouble(prompt);
        if (!val.has_value()) {
            return std::nullopt;
        }
        if (*val > 0.0) {
            return val;
        }
        std::cerr << "Value must be strictly positive.\n";
    }
}

std::optional<PlantSelection> selectPlant() {
    std::cout << "=== Select Controlled Object (Variant 8) ===\n"
              << "1 - Model 1.8 (Linear Autoregressive)\n"
              << "2 - Model 2.10 (Non-linear Tanh-Cubic)\n"
              << "3 - Model 3.2 (Differential Integrator)\n";

    const auto choice = readIntRange("Plant choice (1-3): ", 1, 3);
    if (!choice.has_value()) {
        return std::nullopt;
    }

    const auto y0 = readFiniteDouble("Initial temperature y0: ");
    if (!y0.has_value()) {
        return std::nullopt;
    }

    if (*choice == 1) {
        const auto a1 = readFiniteDouble("a1 (e.g. 0.5): ");
        const auto a2 = readFiniteDouble("a2 (e.g. 0.2): ");
        const auto b1 = readFiniteDouble("b1 (e.g. 0.4): ");
        const auto b2 = readFiniteDouble("b2 (e.g. 0.1): ");
        if (!a1.has_value() || !a2.has_value() || !b1.has_value() || !b2.has_value()) {
            return std::nullopt;
        }
        return PlantSelection{
            std::make_unique<AutoregressivePlant>(*a1, *a2, *b1, *b2, *y0),
            1.0
        };
    }

    if (*choice == 2) {
        const auto a = readFiniteDouble("a (e.g. 0.6): ");
        const auto b = readFiniteDouble("b (e.g. 0.4): ");
        if (!a.has_value() || !b.has_value()) {
            return std::nullopt;
        }
        return PlantSelection{
            std::make_unique<TanhCubicPlant>(*a, *b, *y0),
            1.0
        };
    }

    const auto b = readFiniteDouble("b (e.g. 0.5): ");
    const auto dt = readPositiveDouble("dt (e.g. 0.1): ");
    if (!b.has_value() || !dt.has_value()) {
        return std::nullopt;
    }
    return PlantSelection{
        std::make_unique<IntegratorPlant>(*b, *dt, *y0),
        *dt
    };
}

} // namespace

/**
 * @brief Application entry point.
 * @return 0 on successful completion, non-zero on aborted input.
 */
int main() {
    auto selection = selectPlant();
    if (!selection.has_value()) {
        return 1;
    }

    std::cout << "\n=== PID Controller Parameters ===\n";
    const auto setpoint = readFiniteDouble("Target temperature w (setpoint): ");
    const auto kp = readFiniteDouble("Kp (proportional gain): ");
    const auto ki = readFiniteDouble("Ki (integral gain): ");
    const auto kd = readFiniteDouble("Kd (derivative gain): ");
    const auto dtPrompt = "Sampling step dt (recommended " + std::to_string(selection->defaultDt) + "): ";
    const auto dt = readPositiveDouble(dtPrompt);
    const auto uMin = readFiniteDouble("Actuator lower limit uMin (e.g. -100): ");
    const auto uMax = readFiniteDouble("Actuator upper limit uMax (e.g. 100): ");

    if (!setpoint.has_value() || !kp.has_value() || !ki.has_value() || !kd.has_value()
        || !dt.has_value() || !uMin.has_value() || !uMax.has_value()) {
        return 1;
    }
    if (*uMin >= *uMax) {
        std::cerr << "Error: uMin must be strictly less than uMax.\n";
        return 1;
    }

    PidRegulator regulator(*kp, *ki, *kd, *dt, *uMin, *uMax);
    const auto gains = regulator.discreteGains();
    std::cout << "Discrete recurrent gains: q0=" << gains.q0
              << ", q1=" << gains.q1
              << ", q2=" << gains.q2 << "\n";

    std::cout << "\n=== Simulation Mode ===\n"
              << "1 - Mode A: Fixed number of discrete steps n\n"
              << "2 - Mode B: Run until |e(tau)| <= epsilon (steady state)\n";

    const auto mode = readIntRange("Mode choice (1-2): ", 1, 2);
    if (!mode.has_value()) {
        return 1;
    }

    SimulationSummary summary;
    if (*mode == 1) {
        const auto steps = readIntRange("Number of steps n (1-5000): ", 1, 5000);
        if (!steps.has_value()) {
            return 1;
        }
        summary = ClosedLoopSimulator::runFixedSteps(
            *selection->plant,
            regulator,
            *setpoint,
            static_cast<std::size_t>(*steps)
        );
    } else {
        const auto epsilon = readPositiveDouble("Error tolerance epsilon (e.g. 0.05): ");
        const auto maxSteps = readIntRange("Safety max steps limit (10-10000): ", 10, 10000);
        if (!epsilon.has_value() || !maxSteps.has_value()) {
            return 1;
        }
        summary = ClosedLoopSimulator::runUntilSettled(
            *selection->plant,
            regulator,
            *setpoint,
            *epsilon,
            static_cast<std::size_t>(*maxSteps)
        );
    }

    ClosedLoopSimulator::printTable(std::cout, selection->plant->kind(), summary);

    if (*mode == 2) {
        std::cout << (summary.converged
                          ? "[INFO] Steady state reached within tolerance in "
                          : "[WARNING] Tolerance was NOT reached within max steps; stopped after ")
                  << summary.history.size() << " steps.\n";
    }

    if (const std::string csvFile = "pid_results.csv";
        ClosedLoopSimulator::exportCsv(csvFile, summary)) {
        std::cout << "Data exported to " << csvFile
                  << ". Plot with: py src/plot.py\n";
    } else {
        std::cerr << "Warning: failed to write " << csvFile << "\n";
    }

    return 0;
}