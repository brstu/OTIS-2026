/** @file Control.cpp
 * @brief Расчёт приращения сигнала и сравнение траекторий.
 */
#include "Control.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace pid14 {
Controller::Controller(Gains coefficients, double interval)
    : gains(coefficients), dt(interval) {
    if (!std::isfinite(dt) || dt <= 0 || !std::isfinite(gains.kp) ||
        !std::isfinite(gains.ki) || !std::isfinite(gains.kd)) {
        throw std::invalid_argument("Invalid PID gains or time step");
    }
}

double Controller::update(double error) {
    const double p = gains.kp * (error - last);
    const double i = gains.ki * error * dt;
    const double d = gains.kd * (error - 2 * last + older) / dt;
    const double next = u + p + i + d;
    if (!std::isfinite(next)) {
        throw std::overflow_error("PID overflow. Check input values.");
    }
    u = std::clamp(next, -limit, limit);
    older = last;
    last = error;
    return u;
}

double Result::finalValue() const {
    return rows.empty() ? initial : rows.back().after;
}

Result simulate(const Experiment& c) {
    if (c.steps < 1 || c.steps > 100000 || !std::isfinite(c.target)) {
        throw std::invalid_argument("Use a finite target and 1..100000 steps");
    }
    const bool useTolerance = c.mode == Mode::tolerance;
    if (useTolerance && (!std::isfinite(c.epsilon) || c.epsilon <= 0)) {
        throw std::invalid_argument("Tolerance must be positive");
    }
    auto plant = makePlant(c.kind);
    auto open = makePlant(c.kind);
    Controller pid(c.gains, period(c.kind));
    Result result{c, plant->value(), {}, useTolerance ? Stop::exhausted : Stop::completed};
    const double step = std::clamp(c.target, -Controller::limit, Controller::limit);
    for (int k = 0; k < c.steps; ++k) {
        const double y = plant->value();
        const double error = c.target - y;
        if (useTolerance && std::abs(error) <= c.epsilon) {
            result.stop = Stop::reached;
            break;
        }
        const double u = pid.update(error);
        result.rows.push_back({y, error, u, plant->step(u), open->step(step)});
    }
    // The final permitted step may have reached the threshold.
    if (useTolerance && std::abs(c.target - result.finalValue()) <= c.epsilon) {
        result.stop = Stop::reached;
    }
    return result;
}
}
