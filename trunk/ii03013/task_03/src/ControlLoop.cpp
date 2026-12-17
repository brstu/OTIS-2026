#include "ControlLoop.h"

#include <cmath>
#include <stdexcept>

namespace {

void validate(double setpoint, const LoopConfig& config) {
    if (!std::isfinite(setpoint)) {
        throw std::invalid_argument("Setpoint must be a finite number.");
    }
    if (!std::isfinite(config.dt) || config.dt <= 0.0) {
        throw std::invalid_argument("Sampling period dt must be positive and finite.");
    }
    if (config.mode == SimulationMode::FixedSteps && config.steps < 1) {
        throw std::invalid_argument("Number of steps must be at least 1.");
    }
    if (config.mode == SimulationMode::UntilSteadyState) {
        if (!std::isfinite(config.epsilon) || config.epsilon <= 0.0) {
            throw std::invalid_argument("Epsilon must be positive and finite.");
        }
        if (config.maxSteps < 1) {
            throw std::invalid_argument("Step limit must be at least 1.");
        }
    }
}

void appendRow(LoopResult& result, std::size_t step, double dt,
               double setpoint, double output, double control, double error) {
    result.time.push_back(static_cast<double>(step) * dt);
    result.setpoint.push_back(setpoint);
    result.output.push_back(output);
    result.control.push_back(control);
    result.error.push_back(error);
}

}  // namespace

LoopResult runControlLoop(IPlant& plant, IController& controller,
                          double setpoint, const LoopConfig& config) {
    validate(setpoint, config);

    const bool untilSteady = config.mode == SimulationMode::UntilSteadyState;
    const std::size_t limit = untilSteady ? config.maxSteps : config.steps;

    LoopResult result;
    double y = plant.output();
    double lastControl = 0.0;

    for (std::size_t k = 0; k < limit && !result.diverged && !result.settled; ++k) {
        if (!std::isfinite(y)) {
            result.diverged = true;
        } else {
            const double e = setpoint - y;
            if (untilSteady && std::fabs(e) <= config.epsilon) {
                appendRow(result, k, config.dt, setpoint, y, lastControl, e);
                result.settled = true;
            } else {
                const double u = controller.update(e);
                appendRow(result, k, config.dt, setpoint, y, u, e);
                lastControl = u;
                y = plant.step(u);
            }
        }
    }

    return result;
}