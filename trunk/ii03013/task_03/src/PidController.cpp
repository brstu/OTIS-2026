#include "PidController.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace {

void validate(const PidParams& p) {
    if (!std::isfinite(p.kp) || !std::isfinite(p.ki) || !std::isfinite(p.kd)) {
        throw std::invalid_argument("PID gains must be finite numbers.");
    }
    if (!std::isfinite(p.dt) || p.dt <= 0.0) {
        throw std::invalid_argument("Sampling period dt must be positive and finite.");
    }
    if (std::isnan(p.uMin) || std::isnan(p.uMax) || p.uMin > p.uMax) {
        throw std::invalid_argument("Output limits must satisfy uMin <= uMax.");
    }
}

}  // namespace

PidController::PidController(const PidParams& params) : params_(params) {
    validate(params_);

    q0_ = params_.kp + params_.ki * params_.dt + params_.kd / params_.dt;
    q1_ = -params_.kp - 2.0 * params_.kd / params_.dt;
    q2_ = params_.kd / params_.dt;

    reset();
}

PidParams PidController::fromClassical(double k, double tI, double tD, double dt) {
    if (!(tI > 0.0)) {
        throw std::invalid_argument("Integral time T must be positive.");
    }
    if (!(tD >= 0.0)) {
        throw std::invalid_argument("Derivative time Td must not be negative.");
    }

    PidParams p;
    p.kp = k;
    p.ki = std::isinf(tI) ? 0.0 : k / tI;
    p.kd = k * tD;
    p.dt = dt;
    return p;
}

double PidController::update(double error) {
    if (!std::isfinite(error)) {
        throw std::invalid_argument("Control error must be a finite number.");
    }

    const double increment = q0_ * error + q1_ * prevError1_ + q2_ * prevError2_;
    output_ = std::clamp(output_ + increment, params_.uMin, params_.uMax);

    prevError2_ = prevError1_;
    prevError1_ = error;
    return output_;
}

void PidController::reset() {
    prevError1_ = 0.0;
    prevError2_ = 0.0;
    output_ = std::clamp(0.0, params_.uMin, params_.uMax);
}

double PidController::lastOutput() const { return output_; }
double PidController::q0() const { return q0_; }
double PidController::q1() const { return q1_; }
double PidController::q2() const { return q2_; }
const PidParams& PidController::params() const { return params_; }
