#include "pid_controller.h"
#include <algorithm>

PIDController::PIDController(double Kp, double Ki, double Kd, double dt,
    double u_min, double u_max)
    : Kp(Kp), Ki(Ki), Kd(Kd), dt(dt), u_min(u_min), u_max(u_max),
    e_prev1(0.0), e_prev2(0.0), u_prev(0.0) {
}

void PIDController::reset() {
    e_prev1 = 0.0;
    e_prev2 = 0.0;
    u_prev = 0.0;
}

double PIDController::step(double setpoint, double output) {
    double e = setpoint - output;

    double du = Kp * (e - e_prev1)
        + Ki * e * dt
        + (Kd / dt) * (e - 2.0 * e_prev1 + e_prev2);

    double u = u_prev + du;

    u = std::max(u_min, std::min(u_max, u));

    e_prev2 = e_prev1;
    e_prev1 = e;
    u_prev = u;

    return u;
}