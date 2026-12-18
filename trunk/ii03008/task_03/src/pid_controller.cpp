#include "pid_controller.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

PidController::PidController(double kp, double ki, double kd, double dt,
                             double minimumOutput, double maximumOutput)
    : kp_(kp), ki_(ki), kd_(kd), dt_(dt),
      minimumOutput_(minimumOutput), maximumOutput_(maximumOutput),
      integral_(0.0), previousError_(0.0), hasPreviousError_(false) {
    if (!std::isfinite(kp_) || !std::isfinite(ki_) || !std::isfinite(kd_)
        || !std::isfinite(dt_) || dt_ <= 0.0
        || !std::isfinite(minimumOutput_) || !std::isfinite(maximumOutput_)
        || minimumOutput_ >= maximumOutput_) {
        throw std::invalid_argument("Некорректные параметры ПИД-регулятора");
    }
}

double PidController::compute(double setpoint, double currentOutput) {
    if (!std::isfinite(setpoint) || !std::isfinite(currentOutput)) {
        throw std::invalid_argument("Значения уставки и выхода должны быть конечными");
    }

    const double error = setpoint - currentOutput;
    const double derivative = hasPreviousError_
        ? (error - previousError_) / dt_
        : 0.0;
    const double candidateIntegral = integral_ + ki_ * error * dt_;
    const double candidate = kp_ * error + candidateIntegral + kd_ * derivative;

    const bool saturatedHigh = candidate > maximumOutput_ && error > 0.0;
    const bool saturatedLow = candidate < minimumOutput_ && error < 0.0;
    if (!saturatedHigh && !saturatedLow) {
        integral_ = candidateIntegral;
    }

    previousError_ = error;
    hasPreviousError_ = true;
    const double output = kp_ * error + integral_ + kd_ * derivative;
    return std::clamp(output, minimumOutput_, maximumOutput_);
}

void PidController::reset() {
    integral_ = 0.0;
    previousError_ = 0.0;
    hasPreviousError_ = false;
}
