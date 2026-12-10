#include "pid.h"
#include <algorithm>

PID::PID(double kp, double ki, double kd, double t0, double min_u, double max_u)
    : Kp(kp), Ki(ki), Kd(kd), T0(t0), u_min(min_u), u_max(max_u) {}

void PID::reset() {
    e_prev1 = 0.0; e_prev2 = 0.0; u_prev = 0.0; integral = 0.0;
}

double PID::compute(double setpoint, double current_value) {
    double e = setpoint - current_value;
    
    double delta_u = Kp * (e - e_prev1) + Ki * T0 * e + (Kd / T0) * (e - 2 * e_prev1 + e_prev2);
    double u = u_prev + delta_u;
    
    if (u > u_max) u = u_max;
    if (u < u_min) u = u_min;
    
    e_prev2 = e_prev1;
    e_prev1 = e;
    u_prev = u;
    
    return u;
}