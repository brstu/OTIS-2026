#include "control.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace otis3 {

Pid::Pid(Gains gains, double dt, Limits limits, History history)
    : gains_(gains), dt_(dt), limits_(limits), previousError_(history.previousError),
      olderError_(history.olderError), previousControl_(history.control) {
    if (!std::isfinite(previousControl_) || previousControl_ < limits.lower ||
        previousControl_ > limits.upper || !std::isfinite(previousError_) ||
        !std::isfinite(olderError_)) {
        throw std::invalid_argument("Invalid initial control or error history.");
    }
    if (!std::isfinite(gains.kp) || !std::isfinite(gains.ki) || !std::isfinite(gains.kd)) {
        throw std::invalid_argument("PID gains must be finite.");
    }
    if (!std::isfinite(dt) || dt <= 0) {
        throw std::invalid_argument("Sampling interval must be positive and finite.");
    }
    if (!std::isfinite(limits.lower) || !std::isfinite(limits.upper) ||
        limits.lower >= limits.upper) {
        throw std::invalid_argument("Actuator limits must be finite and the lower limit must be smaller.");
    }
}

double Pid::update(double error) {
    const double p = gains_.kp * (error - previousError_);
    const double i = gains_.ki * dt_ * error;
    const double d = (gains_.kd / dt_) * (error - 2 * previousError_ + olderError_);
    const double requested = previousControl_ + p + i + d;
    if (!std::isfinite(requested)) {
        throw std::overflow_error("PID calculation produced a non-finite result.");
    }

    // Use the applied actuator signal as the starting point for the next increment.
    const double applied = std::clamp(requested, limits_.lower, limits_.upper);
    olderError_ = previousError_;
    previousError_ = error;
    previousControl_ = applied;
    return applied;
}

Trace simulate(const otis::Model& plant, Pid regulator, const Settings& settings,
               std::vector<double> inputs) {
    if (!std::isfinite(settings.target) || !std::isfinite(settings.initial) ||
        !std::isfinite(settings.dt) || settings.dt <= 0 || settings.maxSteps == 0 ||
        !std::isfinite(settings.dt * static_cast<double>(settings.maxSteps))) {
        throw std::invalid_argument("A run needs finite states, a positive interval and at least one step.");
    }
    if (settings.tolerance.has_value() && (!std::isfinite(*settings.tolerance) || *settings.tolerance <= 0)) {
        throw std::invalid_argument("Tolerance must be positive and finite.");
    }

    Trace trace{{settings.initial}, {},
                settings.tolerance.has_value() ? StopReason::stepLimit : StopReason::fixedSteps};

    // Check y[0] too. Every subsequent pass checks the state produced by the previous control.
    for (std::size_t step = 0; ; ++step) {
        const double y = trace.output.back();
        const double error = settings.target - y;
        if (!std::isfinite(error)) {
            throw std::overflow_error("Tracking error is outside the finite range.");
        }
        if (settings.tolerance.has_value() && std::abs(error) <= *settings.tolerance) {
            trace.reason = StopReason::toleranceReached;
            return trace;
        }
        if (step == settings.maxSteps) {
            break;
        }

        trace.control.push_back(regulator.update(error));
        inputs.push_back(trace.control.back());
        const double next = plant.nextValue(y, inputs);
        if (!std::isfinite(next)) {
            throw std::overflow_error("Plant output is outside the finite range.");
        }
        trace.output.push_back(next);
    }
    return trace;
}

std::vector<double> simulateOpenLoop(const otis::Model& plant, double initial,
                                     double input, std::size_t steps,
                                     std::vector<double> inputs) {
    std::vector output{initial};
    for (std::size_t step = 0; step < steps; ++step) {
        inputs.push_back(input);
        const double next = plant.nextValue(output.back(), inputs);
        if (!std::isfinite(next)) {
            throw std::overflow_error("Open-loop output is outside the finite range.");
        }
        output.push_back(next);
    }
    return output;
}

Metrics measure(const Trace& trace, double target, double tolerance) {
    Metrics metrics{std::abs(target - trace.output.back()), 0, std::nullopt, std::nullopt};
    const bool rising = target >= trace.output.front();
    for (std::size_t k = 0; k < trace.output.size(); ++k) {
        const double y = trace.output[k];
        metrics.overshoot = std::max(metrics.overshoot, rising ? y - target : target - y);
        if (std::abs(target - y) <= tolerance) {
            if (!metrics.firstInBand.has_value()) {
                metrics.firstInBand = k;
            }
            if (!metrics.stayedInBandFrom.has_value()) {
                metrics.stayedInBandFrom = k;
            }
        } else {
            metrics.stayedInBandFrom.reset();
        }
    }
    return metrics;
}

} // namespace otis3
