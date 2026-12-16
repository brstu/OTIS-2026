#include <cmath>
#include <cstddef>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <string_view>
#include <vector>

#include "ControlSignal.h"
#include "DiffEquations.h"
#include "DynamicSystem.h"
#include "LinearModels.h"
#include "NonLinearModels.h"
#include "SimulationEngine.h"
#include "StabilityAnalyzer.h"

namespace {

void discardLine() {
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

std::optional<int> promptRangeInt(std::string_view message, int low, int high) {
    while (true) {
        std::cout << message;
        int parsed = 0;
        if (std::cin >> parsed) {
            if (parsed >= low && parsed <= high) {
                return parsed;
            }
            std::cerr << "Value must be inside [" << low << ", " << high << "].\n";
        } else {
            if (std::cin.eof()) {
                return std::nullopt;
            }
            std::cerr << "Invalid integer input. Try again.\n";
            discardLine();
        }
    }
}

std::optional<double> promptFiniteDouble(std::string_view message) {
    while (true) {
        std::cout << message;
        if (double parsed = 0.0; std::cin >> parsed && std::isfinite(parsed)) {
         return parsed;
     }
        if (std::cin.eof()) {
            return std::nullopt;
        }
        std::cerr << "Invalid floating-point number. Try again.\n";
        discardLine();
    }
}

std::optional<double> promptPositiveDouble(std::string_view message) {
    while (true) {
        const auto parsed = promptFiniteDouble(message);
        if (!parsed.has_value()) {
            return std::nullopt;
        }
        if (*parsed > 0.0) {
            return parsed;
        }
        std::cerr << "Value must be strictly positive.\n";
    }
}

struct SelectedSystem {
    std::unique_ptr<DynamicSystem> instance;
    std::string_view label;
};

struct SelectedSignal {
    std::unique_ptr<ControlSignal> instance;
    std::string_view label;
};

std::optional<SelectedSystem> buildSystemInteractively() {
    std::cout << "=== OTIS Lab 2 (Variant 2) ===\n"
              << "1 - Model 1.2 (Linear System with Control Delay k + Stability Check)\n"
              << "2 - Model 2.4 (Logarithmic Cosine Non-linear System)\n"
              << "3 - Model 3.6 (Cubic Growth ODE via Euler Method)\n";

    const auto mode = promptRangeInt("Select model (1-3): ", 1, 3);
    if (!mode.has_value()) {
        return std::nullopt;
    }

    const auto y0 = promptFiniteDouble("Initial state y0: ");
    if (!y0.has_value()) {
        return std::nullopt;
    }

    if (*mode == 1) {
        const auto a = promptFiniteDouble("Coefficient a: ");
        const auto b = promptFiniteDouble("Coefficient b: ");
        const auto k = promptRangeInt("Delay step k (1-100): ", 1, 100);
        if (!a.has_value() || !b.has_value() || !k.has_value()) {
            return std::nullopt;
        }

        const auto delaySteps = static_cast<std::size_t>(*k);
        std::cout << "\n--- Z-plane Stability Analysis ---\n";
        if (StabilityAnalyzer::verifyAndWarn(*a, delaySteps, std::cout)) {
            std::cout << "[INFO] System is asymptotically stable (|a| < 1).\n";
        }

        return SelectedSystem{
            std::make_unique<DelayedLinearModel>(*a, *b, delaySteps, *y0),
            "Model 1.2"
        };
    }

    if (*mode == 2) {
        const auto a = promptFiniteDouble("Coefficient a: ");
        const auto b = promptFiniteDouble("Coefficient b: ");
        if (!a.has_value() || !b.has_value()) {
            return std::nullopt;
        }
        return SelectedSystem{
            std::make_unique<LogCosineModel>(*a, *b, *y0),
            "Model 2.4"
        };
    }

    const auto a = promptFiniteDouble("Coefficient a: ");
    const auto b = promptFiniteDouble("Coefficient b: ");
    const auto dt = promptPositiveDouble("Time step dt (> 0): ");
    if (!a.has_value() || !b.has_value() || !dt.has_value()) {
        return std::nullopt;
    }
    return SelectedSystem{
        std::make_unique<CubicEulerModel>(*a, *b, *dt, *y0),
        "Model 3.6"
    };
}

std::optional<SelectedSignal> buildSignalInteractively() {
    std::cout << "\n=== Input Control Signal ===\n"
              << "1 - Step (u = const)\n"
              << "2 - Impulse (u(0) = 1, u(t>0) = 0)\n"
              << "3 - Harmonic (u(t) = sin(t))\n";

    const auto choice = promptRangeInt("Select signal (1-3): ", 1, 3);
    if (!choice.has_value()) {
        return std::nullopt;
    }

    if (*choice == 1) {
        const auto level = promptFiniteDouble("Step amplitude: ");
        if (!level.has_value()) {
            return std::nullopt;
        }
        return SelectedSignal{std::make_unique<ConstantDrive>(*level), "Step"};
    }

    if (*choice == 2) {
        return SelectedSignal{std::make_unique<UnitImpulseDrive>(1.0), "Impulse"};
    }

    return SelectedSignal{std::make_unique<SineWaveDrive>(1.0, 1.0), "Harmonic"};
}

void outputTrace(
    std::string_view modelLabel,
    std::string_view signalLabel,
    const std::vector<StepRecord>& trace
) {
    std::cout << "\n--- Results: " << modelLabel << " | Signal: " << signalLabel << " ---\n";
    std::cout << std::setw(8) << "Tick"
              << std::setw(15) << "u(t)"
              << std::setw(15) << "y(t+1)\n";
    std::cout << std::fixed << std::setprecision(4);

    std::ofstream csv("simulation_results.csv");
    const bool fileOpen = csv.is_open();
    if (fileOpen) {
        csv << "tick,u,y,model,signal\n";
    }

    for (const auto& rec : trace) {
        std::cout << std::setw(8) << rec.tick
                  << std::setw(15) << rec.input
                  << std::setw(15) << rec.output << "\n";
        if (fileOpen) {
            csv << rec.tick << "," << rec.input << "," << rec.output << ","
                << modelLabel << "," << signalLabel << "\n";
        }
    }

    if (fileOpen) {
        std::cout << "\nExported to simulation_results.csv\n";
    }
}

} // namespace

int main() {
    auto system = buildSystemInteractively();
    if (!system.has_value()) {
        return 1;
    }

    auto signal = buildSignalInteractively();
    if (!signal.has_value()) {
        return 1;
    }

    const auto steps = promptRangeInt("\nSimulation steps n (1-10000): ", 1, 10000);
    if (!steps.has_value()) {
        return 1;
    }

    const auto trace = SimulationRunner::execute(
        *system->instance,
        *signal->instance,
        static_cast<std::size_t>(*steps)
    );
    outputTrace(system->label, signal->label, trace);
    return 0;
}