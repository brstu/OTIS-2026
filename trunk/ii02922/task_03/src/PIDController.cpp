#include "PIDController.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace {

void validateLimits(double uMin, double uMax) {
    if (!std::isfinite(uMin) || !std::isfinite(uMax)) {
        throw std::invalid_argument("Границы управления должны быть конечными");
    }
    if (uMin >= uMax) {
        throw std::invalid_argument("uMin должен быть меньше uMax");
    }
}

void validateDt(double dt) {
    if (!std::isfinite(dt) || dt <= 0.0) {
        throw std::invalid_argument("Шаг квантования dt должен быть > 0");
    }
}

}  // namespace

PIDController::PIDController(double kp, double ki, double kd, double dt,
                             double uMin, double uMax)
    : kp_(kp),
      ki_(ki),
      kd_(kd),
      dt_(dt),
      uMin_(uMin),
      uMax_(uMax) {
    validateFinite(kp, "Kp");
    validateFinite(ki, "Ki");
    validateFinite(kd, "Kd");
    validateDt(dt);
    validateLimits(uMin, uMax);
}

void PIDController::validateFinite(double value, const std::string& name) {
    if (!std::isfinite(value)) {
        throw std::invalid_argument("Параметр " + name + " должен быть конечным");
    }
}

void PIDController::reset() {
    uPrev_ = 0.0;
    ePrev1_ = 0.0;
    ePrev2_ = 0.0;
    lastDelta_ = 0.0;
    saturated_ = false;
}

void PIDController::setGains(double kp, double ki, double kd) {
    validateFinite(kp, "Kp");
    validateFinite(ki, "Ki");
    validateFinite(kd, "Kd");
    kp_ = kp;
    ki_ = ki;
    kd_ = kd;
}

void PIDController::setLimits(double uMin, double uMax) {
    validateLimits(uMin, uMax);
    uMin_ = uMin;
    uMax_ = uMax;
}

void PIDController::setDt(double dt) {
    validateDt(dt);
    dt_ = dt;
}

double PIDController::step(double setpoint, double output) {
    return stepError(setpoint - output);
}

double PIDController::stepError(double error) {
    // Инкрементальная форма ПИД-закона:
    //   du = Kp*(e-e1) + Ki*e*dt + (Kd/dt)*(e - 2*e1 + e2).
    const double proportional = kp_ * (error - ePrev1_);
    const double integral = ki_ * error * dt_;
    const double derivative = (kd_ / dt_) * (error - 2.0 * ePrev1_ + ePrev2_);
    const double delta = proportional + integral + derivative;

    const double raw = uPrev_ + delta;
    const double clamped = std::max(uMin_, std::min(uMax_, raw));

    lastDelta_ = delta;
    saturated_ = (raw > uMax_) || (raw < uMin_);

    // Сохраняем именно ограниченное значение: это встроенный anti-windup.
    uPrev_ = clamped;
    ePrev2_ = ePrev1_;
    ePrev1_ = error;

    return uPrev_;
}

double PIDController::q0() const {
    return kp_ + ki_ * dt_ + kd_ / dt_;
}

double PIDController::q1() const {
    return -kp_ - 2.0 * kd_ / dt_;
}

double PIDController::q2() const {
    return kd_ / dt_;
}
