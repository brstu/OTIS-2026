/**
 * @file PIDController.h
 * @brief Дискретный ПИД-регулятор (инкрементальная форма).
 */
#pragma once

/**
 * @class PIDController
 * @brief Реализует дискретный ПИД-закон с anti-windup и ограничением выхода.
 */
class PIDController {
public:
    /**
     * @param Kp пропорциональный коэффициент
     * @param Ki интегральный коэффициент
     * @param Kd дифференциальный коэффициент
     * @param dt шаг дискретизации
     * @param uMin нижняя граница управляющего сигнала
     * @param uMax верхняя граница управляющего сигнала
     */
    PIDController(double Kp, double Ki, double Kd, double dt,
                  double uMin, double uMax);

    /**
     * @brief Вычисляет новое значение управляющего воздействия.
     * @param setpoint заданное значение
     * @param measured текущее значение объекта
     * @return управляющий сигнал u
     */
    double compute(double setpoint, double measured);

    /// Сброс внутреннего состояния регулятора.
    void reset();

private:
    double Kp_;
    double Ki_;
    double Kd_;
    double dt_;
    double uMin_;
    double uMax_;
    double e1_ = 0.0;   ///< ошибка на предыдущем шаге
    double e2_ = 0.0;   ///< ошибка на позапрошлом шаге
    double u_ = 0.0;    ///< текущее управляющее воздействие
};
