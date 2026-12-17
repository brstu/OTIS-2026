#include "PIDController.h"
#include <algorithm>

PIDController::PIDController(double Kp, double Ki, double Kd, double dt,
                             double uMin, double uMax)
    : Kp_(Kp), Ki_(Ki), Kd_(Kd), dt_(dt), uMin_(uMin), uMax_(uMax) {}

double PIDController::compute(double setpoint, double measured) {
    const double e = setpoint - measured;

    // Инкрементальная форма
    const double dU = Kp_ * (e - e1_)
                    + Ki_ * e * dt_
                    + (Kd_ / dt_) * (e - 2.0 * e1_ + e2_);

    double uNew = u_ + dU;

    // Anti-windup / ограничение
    if (uNew > uMax_) uNew = uMax_;
    if (uNew < uMin_) uNew = uMin_;

    u_ = uNew;
    e2_ = e1_;
    e1_ = e;
    return u_;
}

void PIDController::reset() {
    e1_ = 0.0;
    e2_ = 0.0;
    u_ = 0.0;
}
