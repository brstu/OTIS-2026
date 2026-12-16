/**
 * @file pid_controller.cpp
 * @brief Реализация методов класса дискретного ПИД-регулятора PIDController.
 * @author Стельмашук А. К. (ii03024)
 * @date 2026
 */

#include "pid_controller.h"
#include <stdexcept>

PIDController::PIDController(double kp, double ki, double kd, double dt,
                             double u_min, double u_max)
    : kp(kp), ki(ki), kd(kd), dt(dt), u_min(u_min), u_max(u_max),
      u_prev(0.0), e_prev1(0.0), e_prev2(0.0) {
    if (dt <= 0.0) {
        throw std::invalid_argument("Sampling step dt must be positive");
    }
    if (u_min > u_max) {
        throw std::invalid_argument("u_min cannot exceed u_max");
    }
}

double PIDController::compute(double setpoint, double measured) {
    double error = setpoint - measured;

    double p_term = kp * (error - e_prev1);
    double i_term = ki * error * dt;
    double d_term = (kd / dt) * (error - 2.0 * e_prev1 + e_prev2);

    double delta_u = p_term + i_term + d_term;
    double u = u_prev + delta_u;

    // Ограничение управляющего сигнала (Clamping / Anti-windup)
    if (u > u_max) {
        u = u_max;
    } else if (u < u_min) {
        u = u_min;
    }

    e_prev2 = e_prev1;
    e_prev1 = error;
    u_prev = u;

    return u;
}

void PIDController::reset() {
    u_prev = 0.0;
    e_prev1 = 0.0;
    e_prev2 = 0.0;
}

void PIDController::setGains(double new_kp, double new_ki, double new_kd) {
    kp = new_kp;
    ki = new_ki;
    kd = new_kd;
}

void PIDController::setLimits(double min_val, double max_val) {
    if (min_val > max_val) {
        throw std::invalid_argument("u_min cannot exceed u_max");
    }
    u_min = min_val;
    u_max = max_val;
}
