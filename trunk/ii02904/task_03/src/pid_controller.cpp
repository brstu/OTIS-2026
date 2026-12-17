#include "pid_controller.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

PIDController::PIDController(double kp, double ki, double kd,
                             double minimumOutput, double maximumOutput)
    : kp_(kp), ki_(ki), kd_(kd),
      minimumOutput_(minimumOutput), maximumOutput_(maximumOutput)
{
    if (minimumOutput >= maximumOutput) {
        throw std::invalid_argument("Минимальный выход должен быть меньше максимального.");
    }
}

double PIDController::calculate(double error, double dt)
{
    if (!std::isfinite(error) || !std::isfinite(dt) || dt <= 0.0) {
        throw std::invalid_argument("Ошибка и шаг времени должны быть конечными; dt > 0.");
    }

    const double proportional =
        kp_ * (error - previousError_);
    const double integral =
        ki_ * error * dt;
    const double derivative =
        kd_ / dt * (error - 2.0 * previousError_ + previousError2_);

    double nextOutput = previousOutput_ + proportional + integral + derivative;

    if (nextOutput > maximumOutput_ && integral > 0.0) {
        nextOutput = previousOutput_ + proportional + derivative;
    } else if (nextOutput < minimumOutput_ && integral < 0.0) {
        nextOutput = previousOutput_ + proportional + derivative;
    }

    nextOutput = std::clamp(nextOutput, minimumOutput_, maximumOutput_);

    previousError2_ = previousError_;
    previousError_ = error;
    previousOutput_ = nextOutput;
    return nextOutput;
}

void PIDController::reset(double initialOutput)
{
    previousError_ = 0.0;
    previousError2_ = 0.0;
    previousOutput_ = std::clamp(initialOutput, minimumOutput_, maximumOutput_);
}

double PIDController::kp() const { return kp_; }
double PIDController::ki() const { return ki_; }
double PIDController::kd() const { return kd_; }
double PIDController::output() const { return previousOutput_; }
