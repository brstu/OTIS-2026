#include "simulation.hpp"

#include <cmath>
#include <stdexcept>

namespace {
class NonFiniteSimulationResult final : public std::runtime_error {
public:
    NonFiniteSimulationResult()
        : std::runtime_error("Расчет привел к не конечному значению") {}
};
}

Simulation::Simulation(Model& model, PidController& controller)
    : model_(model), controller_(controller) {}

SimulationResult Simulation::runFixedSteps(double setpoint, int steps) {
    if (steps <= 0) {
        throw std::invalid_argument("Число шагов должно быть положительным");
    }
    return run(setpoint, steps, 0.0, 0);
}

SimulationResult Simulation::runUntilConverged(double setpoint, double tolerance,
                                                int maximumSteps, int stableSamples) {
    if (!std::isfinite(tolerance) || tolerance <= 0.0
        || maximumSteps <= 0 || stableSamples <= 0) {
        throw std::invalid_argument("Некорректные параметры режима сходимости");
    }
    return run(setpoint, maximumSteps, tolerance, stableSamples);
}

SimulationResult Simulation::run(double setpoint, int maximumSteps,
                                 double tolerance, int stableSamples) {
    if (!std::isfinite(setpoint)) {
        throw std::invalid_argument("Уставка должна быть конечным числом");
    }

    model_.reset();
    controller_.reset();
    SimulationResult result{{}, false};
    int consecutiveStableSteps = 0;

    for (int step = 0; step < maximumSteps; ++step) {
        const double control = controller_.compute(setpoint, model_.output());
        const double output = model_.step(control);
        const double error = setpoint - output;
        if (!std::isfinite(output) || !std::isfinite(control)) {
            throw NonFiniteSimulationResult();
        }

        result.rows.push_back({step, setpoint, error, control, output});
        if (stableSamples > 0 && std::abs(error) <= tolerance) {
            ++consecutiveStableSteps;
            if (consecutiveStableSteps >= stableSamples) {
                result.converged = true;
                break;
            }
        } else {
            consecutiveStableSteps = 0;
        }
    }
    return result;
}
