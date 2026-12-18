/** @file pid.cpp @brief Controller update and plant feedback loop. */
#include "pid.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>

Pid::Pid(Gains gains) : gains_(gains) {
    for (double gain : {gains.kp, gains.ki, gains.kd}) {
        if (!std::isfinite(gain) || gain < 0.0) {
            throw std::invalid_argument("PID gains must be finite and nonnegative");
        }
    }
}

double Pid::update(double error, double dt) {
    if (!std::isfinite(error) || !std::isfinite(dt) || dt <= 0.0) {
        throw std::invalid_argument("PID requires finite error and positive dt");
    }

    const double derivative = previousError_.has_value() ? (error - *previousError_) / dt : 0.0;
    const double integral = std::clamp(integral_ + error * dt, -10.0, 10.0);
    const double raw = gains_.kp * error + gains_.ki * integral + gains_.kd * derivative;
    if (!std::isfinite(raw)) {
        throw std::overflow_error("Control signal overflow");
    }

    integral_ = integral;
    previousError_ = error;
    return std::clamp(raw, 0.0, 3.0);
}

Run regulate(const Model& plant, Gains gains, const Config& c) {
    if (!std::isfinite(c.reference) || c.reference < 0.0 ||
        !std::isfinite(c.dt) || c.dt <= 0.0 || c.steps == 0 || c.steps > 100000 ||
        !std::isfinite(c.initialOutput) || !std::isfinite(c.previousOutput) ||
        !std::isfinite(c.initialInput) || c.initialInput < 0.0 || c.initialInput > 3.0 || c.inputDelay > 100000 ||
        (c.epsilon.has_value() && (!std::isfinite(*c.epsilon) || *c.epsilon <= 0.0))) {
        throw std::invalid_argument("Invalid simulation parameters");
    }

    Pid regulator(gains);
    Run run;
    run.samples.reserve(c.steps + 1);
    run.samples.push_back({0, c.initialOutput, c.reference - c.initialOutput,
                           c.initialInput, c.initialOutput});
    std::vector feedbackInputs(c.inputDelay, c.initialInput);
    auto openInputs = feedbackInputs;
    feedbackInputs.reserve(c.steps + c.inputDelay);
    openInputs.reserve(c.steps + c.inputDelay);
    double y = c.initialOutput;
    double previousY = c.previousOutput;
    double baseline = y;
    double previousBaseline = previousY;
    for (std::size_t step = 0; step < c.steps; ++step) {
        const double error = c.reference - y;
        if (c.epsilon.has_value() && std::abs(error) <= *c.epsilon) {
            run.reachedTolerance = true;
            return run;
        }

        const double u = regulator.update(error, c.dt);
        feedbackInputs.push_back(u);
        openInputs.push_back(1.0);
        const double next = plant.nextStep({step + c.inputDelay, y, previousY, u, feedbackInputs, c.dt});
        const double openNext = plant.nextStep({step + c.inputDelay, baseline, previousBaseline, 1.0, openInputs, c.dt});
        if (!std::isfinite(next) || !std::isfinite(openNext)) {
            throw std::overflow_error("Plant state diverged at step " + std::to_string(step + 1));
        }

        run.samples.push_back({step + 1, next, c.reference - next, u, openNext});
        previousY = y;
        y = next;
        previousBaseline = baseline;
        baseline = openNext;
    }

    run.reachedTolerance = c.epsilon.has_value() && std::abs(run.samples.back().error) <= *c.epsilon;
    return run;
}
