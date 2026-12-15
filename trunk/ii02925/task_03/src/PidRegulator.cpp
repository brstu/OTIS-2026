/**
 * @file PidRegulator.cpp
 * @brief Implementation of the discrete incremental PID controller.
 */

#include "PidRegulator.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>

namespace {

void checkFiniteParam(double value, const char* name) {
    if (!std::isfinite(value)) {
        throw std::invalid_argument(std::string(name) + " must be finite.");
    }
}

} // namespace

PidRegulator::PidRegulator(
    double kp,
    double ki,
    double kd,
    double dt,
    double uMin,
    double uMax
)
    : kp_(kp),
      ki_(ki),
      kd_(kd),
      dt_(dt),
      uMin_(uMin),
      uMax_(uMax) {
    checkFiniteParam(kp, "Kp");
    checkFiniteParam(ki, "Ki");
    checkFiniteParam(kd, "Kd");
    checkFiniteParam(dt, "dt");
    checkFiniteParam(uMin, "uMin");
    checkFiniteParam(uMax, "uMax");

    if (dt <= 0.0) {
        throw std::invalid_argument("Sampling period dt must be strictly positive.");
    }
    if (uMin >= uMax) {
        throw std::invalid_argument("Actuator limit uMin must be strictly less than uMax.");
    }
}

double PidRegulator::compute(double error) {
    checkFiniteParam(error, "error");

    const double pTerm = kp_ * (error - prevError1_);
    const double iTerm = ki_ * error * dt_;
    const double dTerm = (kd_ / dt_) * (error - 2.0 * prevError1_ + prevError2_);
    const double deltaU = pTerm + iTerm + dTerm;

    const double saturatedOutput = std::clamp(prevOutput_ + deltaU, uMin_, uMax_);

    prevError2_ = prevError1_;
    prevError1_ = error;
    prevOutput_ = saturatedOutput;

    return saturatedOutput;
}

void PidRegulator::reset() noexcept {
    prevError1_ = 0.0;
    prevError2_ = 0.0;
    prevOutput_ = 0.0;
}

DiscretePidGains PidRegulator::discreteGains() const noexcept {
    const double dFactor = kd_ / dt_;
    return DiscretePidGains{
        kp_ + ki_ * dt_ + dFactor,
        -kp_ - 2.0 * dFactor,
        dFactor
    };
}

double PidRegulator::lastOutput() const noexcept {
    return prevOutput_;
}