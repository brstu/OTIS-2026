/**
 * @file PidController.cpp
 * @brief Реализация инкрементного ПИД-регулятора.
 */

#include "PidController.h"
#include <algorithm>

PidController::PidController(double kp, double ki, double kd, double dtVal, double minVal, double maxVal)
    : Kp(kp), Ki(ki), Kd(kd), dt(dtVal), minOut(minVal), maxOut(maxVal) {}

void PidController::reset() {
    ePrev1 = 0.0;
    ePrev2 = 0.0;
    uPrev = 0.0;
}

double PidController::compute(double target, double current) {
    const double error = target - current;

    // deltaU = Kp*(e - e1) + Ki*dt*e + (Kd/dt)*(e - 2*e1 + e2)
    const double deltaU = Kp * (error - ePrev1)
        + Ki * dt * error
        + (Kd / dt) * (error - 2.0 * ePrev1 + ePrev2);

    double u = uPrev + deltaU;

    // Защита актуатора от насыщения
    u = std::clamp(u, minOut, maxOut);

    ePrev2 = ePrev1;
    ePrev1 = error;
    uPrev = u;

    return u;
}