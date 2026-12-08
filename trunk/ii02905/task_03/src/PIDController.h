
#pragma once

/**
 * @file PIDController.h
 * @brief Объявление ПИД-регулятора.
 */

/**
 * @class PIDController
 * @brief Реализует пропорционально-интегрально-дифференциальный регулятор.
 */
class PIDController
{
private:
    double kp;
    double ki;
    double kd;

    double integral;
    double previousError;
    double outputMin;
    double outputMax;

public:
    /**
     * @brief Создаёт ПИД-регулятор.
     * @param kp Пропорциональный коэффициент.
     * @param ki Интегральный коэффициент.
     * @param kd Дифференциальный коэффициент.
     * @param outputMin Минимальное управляющее воздействие.
     * @param outputMax Максимальное управляющее воздействие.
     */
    PIDController(double kp, double ki, double kd,
                  double outputMin = -10.0,
                  double outputMax = 10.0);

    /**
     * @brief Рассчитывает управляющее воздействие.
     * @param setpoint Заданное значение.
     * @param currentValue Текущее значение объекта.
     * @param dt Шаг времени.
     * @return Управляющее воздействие.
     */
    double calculate(double setpoint, double currentValue, double dt);

    /**
     * @brief Сбрасывает внутреннее состояние регулятора.
     */
    void reset();

    /**
     * @brief Возвращает текущую интегральную составляющую.
     */
    double getIntegral() const;
};
