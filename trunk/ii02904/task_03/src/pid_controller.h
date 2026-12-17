#pragma once

/**
 * @brief Дискретный ПИД-регулятор.
 *
 * Реализует позиционный инкрементный закон:
 * u(t) = u(t-1) + Kp*(e(t)-e(t-1))
 *             + Ki*e(t)*dt
 *             + Kd/dt*(e(t)-2e(t-1)+e(t-2)).
 */
class PIDController {
public:
    PIDController(double kp, double ki, double kd,
                  double minimumOutput = -100.0,
                  double maximumOutput = 100.0);

    /** @brief Вычисляет управляющее воздействие на одном шаге. */
    double calculate(double error, double dt);

    /** @brief Сбрасывает историю ошибок и управляющего воздействия. */
    void reset(double initialOutput = 0.0);

    double kp() const;
    double ki() const;
    double kd() const;
    double output() const;

private:
    double kp_;
    double ki_;
    double kd_;
    double minimumOutput_;
    double maximumOutput_;
    double previousError_ = 0.0;
    double previousError2_ = 0.0;
    double previousOutput_ = 0.0;
};
