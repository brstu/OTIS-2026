
#pragma once

class PIDController {
private:
    double kp;
    double ki;
    double kd;
    double integral{0.0};
    double previousError{0.0};
    double outputMin;
    double outputMax;

public:
    /**
     * @brief Создаёт ПИД-регулятор.
     */
    PIDController(double kp, double ki, double kd,
                  double outputMin = -10.0,
                  double outputMax = 10.0);

    double calculate(double setpoint, double currentValue, double dt);

    void reset();

    double getIntegral() const;
};
