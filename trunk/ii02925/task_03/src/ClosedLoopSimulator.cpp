/**
 * @file ClosedLoopSimulator.cpp
 * @brief Implementation of closed-loop PID simulation modes, table printing, and CSV export.
 */

#include "ClosedLoopSimulator.h"

#include <cmath>
#include <fstream>
#include <iomanip>
#include <stdexcept>

namespace {

const char* labelForPlant(PlantKind plantKind) noexcept {
    switch (plantKind) {
        case PlantKind::Linear18:
            return "Model 1.8 (Linear Autoregressive)";
        case PlantKind::NonLinear210:
            return "Model 2.10 (Non-linear Tanh-Cubic)";
        case PlantKind::Differential32:
            return "Model 3.2 (Differential Integrator)";
    }
    return "Unknown Plant";
}

} // namespace

SimulationSummary ClosedLoopSimulator::runFixedSteps(
    ControlPlant& plant,
    PidRegulator& regulator,
    double setpoint,
    std::size_t steps
) {
    if (!std::isfinite(setpoint)) {
        throw std::invalid_argument("Setpoint must be finite.");
    }
    if (steps == 0) {
        throw std::invalid_argument("Number of simulation steps must be greater than zero.");
    }

    plant.reset();
    regulator.reset();

    SimulationSummary result;
    result.history.reserve(steps);

    for (std::size_t tau = 0; tau < steps; ++tau) {
        const double yBefore = plant.currentOutput();
        const double error = setpoint - yBefore;
        const double controlSignal = regulator.compute(error);
        const double yAfter = plant.step(controlSignal);

        result.history.push_back(SimulationPoint{
            tau,
            setpoint,
            yBefore,
            yAfter,
            error,
            controlSignal
        });
    }

    return result;
}

SimulationSummary ClosedLoopSimulator::runUntilSettled(
    ControlPlant& plant,
    PidRegulator& regulator,
    double setpoint,
    double epsilon,
    std::size_t maxSteps,
    std::size_t holdSteps
) {
    if (!std::isfinite(setpoint)) {
        throw std::invalid_argument("Setpoint must be finite.");
    }
    if (!std::isfinite(epsilon) || epsilon <= 0.0) {
        throw std::invalid_argument("Error threshold epsilon must be finite and positive.");
    }
    if (maxSteps == 0 || holdSteps == 0) {
        throw std::invalid_argument("maxSteps and holdSteps must be greater than zero.");
    }

    plant.reset();
    regulator.reset();

    SimulationSummary result;
    std::size_t settledStreak = 0;

    for (std::size_t tau = 0; tau < maxSteps; ++tau) {
        const double yBefore = plant.currentOutput();
        const double error = setpoint - yBefore;
        const double controlSignal = regulator.compute(error);
        const double yAfter = plant.step(controlSignal);

        result.history.push_back(SimulationPoint{
            tau,
            setpoint,
            yBefore,
            yAfter,
            error,
            controlSignal
        });

        const double postError = std::abs(setpoint - yAfter);
        if (postError <= epsilon) {
            ++settledStreak;
            if (settledStreak >= holdSteps) {
                result.converged = true;
                break;
            }
        } else {
            settledStreak = 0;
        }
    }

    return result;
}

void ClosedLoopSimulator::printTable(
    std::ostream& out,
    PlantKind plantKind,
    const SimulationSummary& summary
) {
    out << "\n=== Closed-Loop PID Simulation: " << labelForPlant(plantKind) << " ===\n";
    out << "+-------+------------+------------+------------+------------+------------+\n";
    out << "|  Step |    w(t)    |    y(t)    |   y(t+1)   |    e(t)    |    u(t)    |\n";
    out << "+-------+------------+------------+------------+------------+------------+\n";

    out << std::fixed << std::setprecision(4);
    for (const auto& p : summary.history) {
        out << "| " << std::setw(5) << p.step
            << " | " << std::setw(10) << p.setpoint
            << " | " << std::setw(10) << p.outputBefore
            << " | " << std::setw(10) << p.outputAfter
            << " | " << std::setw(10) << p.error
            << " | " << std::setw(10) << p.controlSignal << " |\n";
    }
    out << "+-------+------------+------------+------------+------------+------------+\n";
}

bool ClosedLoopSimulator::exportCsv(
    const std::string& filePath,
    const SimulationSummary& summary
) {
    std::ofstream file(filePath);
    if (!file.is_open()) {
        return false;
    }

    file << "step,setpoint,y_before,y_after,error,control_u\n";
    file << std::fixed << std::setprecision(6);
    for (const auto& p : summary.history) {
        file << p.step << ","
             << p.setpoint << ","
             << p.outputBefore << ","
             << p.outputAfter << ","
             << p.error << ","
             << p.controlSignal << "\n";
    }

    return file.good();
}