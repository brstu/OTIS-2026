
/**
 * @file pid_controller.cpp
 * @brief Реализация дискретного ПИД-регулятора.
 */
#include "pid_controller.hpp"

#include <algorithm>

PIDController::PIDController(
    const PIDGains& gains,
    const ActuatorLimits& limits)
    : gains_(gains),
      limits_(limits) {

    if (gains_.dt <= 0.0) {
        gains_.dt = 1.0;
    }

    if (limits_.minimum > limits_.maximum) {
        std::swap(limits_.minimum, limits_.maximum);
    }
}

double PIDController::update(double setpoint, double measurement) {
    const double error = setpoint - measurement;

    const double proportional =
        gains_.kp * (error - previousError_);

    const double integral =
        gains_.ki * error * gains_.dt;

    const double derivative =
        (gains_.kd / gains_.dt) *
        (error - 2.0 * previousError_ + previousPreviousError_);

    const double rawOutput =
        previousOutput_ + proportional + integral + derivative;

    const double output = std::clamp(
        rawOutput,
        limits_.minimum,
        limits_.maximum
    );

    previousPreviousError_ = previousError_;
    previousError_ = error;
    previousOutput_ = limits_.antiWindup ? output : rawOutput;

    return output;
}

void PIDController::reset(double initialOutput) {
    previousOutput_ = std::clamp(
        initialOutput,
        limits_.minimum,
        limits_.maximum
    );

    previousError_ = 0.0;
    previousPreviousError_ = 0.0;
}

double PIDController::lastOutput() const {
    return previousOutput_;
}

PIDGains PIDController::gains() const {
    return gains_;
}

ActuatorLimits PIDController::limits() const {
    return limits_;
}
