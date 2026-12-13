#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <string>
#include <vector>

#include "DiffEquations.h"
#include "ISignalSource.h"
#include "LinearModels.h"
#include "Model.h"
#include "NonLinearModels.h"
#include "Simulation.h"
#include "StabilityAnalyzer.h"

namespace {

void clearInputStream() {
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

bool readIntInRange(const std::string& prompt, int minVal, int maxVal, int& outValue) {
    while (true) {
        std::cout << prompt;
        if (std::cin >> outValue) {
            if (outValue >= minVal && outValue <= maxVal) {
                return true;
            }
            std::cerr << "Error: value must be between " << minVal << " and " << maxVal << ".\n";
        } else {
            if (std::cin.eof()) {
                return false;
            }
            std::cerr << "Error: invalid integer input. Please try again.\n";
            clearInputStream();
        }
    }
}

bool readDouble(const std::string& prompt, double& outValue) {
    while (true) {
        std::cout << prompt;
        if (std::cin >> outValue && std::isfinite(outValue)) {
            return true;
        }
        if (std::cin.eof()) {
            return false;
        }
        std::cerr << "Error: invalid number. Please try again.\n";
        clearInputStream();
    }
}

bool readPositiveDouble(const std::string& prompt, double& outValue) {
    while (true) {
        if (!readDouble(prompt, outValue)) {
            return false;
        }
        if (outValue > 0.0) {
            return true;
        }
        std::cerr << "Error: value must be strictly greater than 0.\n";
    }
}

std::unique_ptr<Model> createModelFromInput(std::string& modelLabel) {
    std::cout << "=== Select Mathematical Model (Variant 8) ===\n"
              << "1 - Model 1.8 (Linear Autoregressive + Stability Analysis)\n"
              << "2 - Model 2.10 (Non-linear Hyperbolic Tangent)\n"
              << "3 - Model 3.2 (Differential Equation, Euler Method)\n";

    int modelChoice = 0;
    if (!readIntInRange("Choice (1-3): ", 1, 3, modelChoice)) {
        return nullptr;
    }

    double y0 = 0.0;
    if (!readDouble("\nEnter initial value y0: ", y0)) {
        return nullptr;
    }

    if (modelChoice == 1) {
        double a1 = 0.0;
        double a2 = 0.0;
        double b1 = 0.0;
        double b2 = 0.0;
        if (!readDouble("Enter a1: ", a1) ||
            !readDouble("Enter a2: ", a2) ||
            !readDouble("Enter b1: ", b1) ||
            !readDouble("Enter b2: ", b2)) {
            return nullptr;
        }

        std::cout << "\n--- Pre-simulation Stability Check (Z-plane) ---\n";
        if (StabilityAnalyzer::checkAndWarn(a1, a2, std::cout)) {
            std::cout << "[INFO] System is asymptotically stable (all roots satisfy |z| < 1).\n";
        }
        modelLabel = "Model 1.8";
        return std::make_unique<Model1_8>(a1, a2, b1, b2, y0);
    }

    if (modelChoice == 2) {
        double a = 0.0;
        double b = 0.0;
        if (!readDouble("Enter a: ", a) || !readDouble("Enter b: ", b)) {
            return nullptr;
        }
        modelLabel = "Model 2.10";
        return std::make_unique<Model2_10>(a, b, y0);
    }

    double b = 0.0;
    double dt = 0.1;
    if (!readDouble("Enter b: ", b) || !readPositiveDouble("Enter time step dt (> 0): ", dt)) {
        return nullptr;
    }
    modelLabel = "Model 3.2";
    return std::make_unique<Model3_2>(b, dt, y0);
}

std::unique_ptr<ISignalSource> createSignalFromInput(std::string& signalName) {
    std::cout << "\n=== Select Input Signal u(t) ===\n"
              << "1 - Step (u = const)\n"
              << "2 - Impulse (u(0) = A, u(t>0) = 0)\n"
              << "3 - Harmonic (u(t) = sin(t))\n";

    int signalChoice = 0;
    if (!readIntInRange("Choice (1-3): ", 1, 3, signalChoice)) {
        return nullptr;
    }

    if (signalChoice == 1) {
        double stepAmp = 1.0;
        if (!readDouble("Enter step amplitude u_const: ", stepAmp)) {
            return nullptr;
        }
        signalName = "Step";
        return std::make_unique<StepSignal>(stepAmp);
    }

    if (signalChoice == 2) {
        signalName = "Impulse";
        return std::make_unique<ImpulseSignal>(1.0);
    }

    signalName = "Harmonic";
    return std::make_unique<HarmonicSignal>(1.0, 1.0);
}

void printAndExportResults(
    const std::string& modelLabel,
    const std::string& signalName,
    const std::vector<SimulationPoint>& points
) {
    std::cout << "\n--- Simulation: " << modelLabel
              << " | Signal: " << signalName << " ---\n\n";
    std::cout << std::setw(8) << "Step"
              << std::setw(15) << "u(t)"
              << std::setw(15) << "y(t+1)\n\n";
    std::cout << std::fixed << std::setprecision(4);

    std::ofstream csv("results.csv");
    bool csvReady = csv.is_open();
    if (csvReady) {
        csv << "step,u,y,model,signal\n";
    } else {
        std::cerr << "[WARNING] Could not open results.csv for writing.\n";
    }

    for (const auto& pt : points) {
        std::cout << std::setw(8) << pt.step
                  << std::setw(15) << pt.u
                  << std::setw(15) << pt.y << "\n";
        if (csvReady) {
            csv << pt.step << "," << pt.u << "," << pt.y << ","
                << modelLabel << "," << signalName << "\n";
        }
    }

    if (csvReady) {
        csv.close();
        std::cout << "\nResults exported to results.csv\n";
    }
}

} // namespace

int main() {
    std::string modelLabel;
    std::unique_ptr<Model> model = createModelFromInput(modelLabel);
    if (!model) {
        return 1;
    }

    std::string signalName;
    std::unique_ptr<ISignalSource> signal = createSignalFromInput(signalName);
    if (!signal) {
        return 1;
    }

    int steps = 0;
    if (!readIntInRange("\nEnter number of simulation steps n (1-10000): ", 1, 10000, steps)) {
        return 1;
    }

    std::vector<SimulationPoint> points = runSimulation(*model, *signal, steps);
    printAndExportResults(modelLabel, signalName, points);
    return 0;
}