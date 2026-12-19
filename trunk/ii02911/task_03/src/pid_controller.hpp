
/**
 * @file pid_controller.hpp
 * @brief Дискретный ПИД-регулятор с ограничением управления и Anti-Windup.
 */
#pragma once

/**
 * @brief Настройки дискретного ПИД-регулятора.
 */
struct PIDGains {
    double kp;
    double ki;
    double kd;
    double dt;
};

/**
 * @brief Ограничения исполнительного сигнала.
 */
struct ActuatorLimits {
    double minimum;
    double maximum;
    bool antiWindup;
};

/**
 * @brief ПИД-регулятор в приращённой (скоростной) форме.
 */
class PIDController {
private:
    PIDGains gains_;
    ActuatorLimits limits_;

    double previousOutput_{0.0};
    double previousError_{0.0};
    double previousPreviousError_{0.0};

public:
    PIDController(const PIDGains& gains, const ActuatorLimits& limits);

    double update(double setpoint, double measurement);
    void reset(double initialOutput = 0.0);

    double lastOutput() const;
    PIDGains gains() const;
    ActuatorLimits limits() const;
};
