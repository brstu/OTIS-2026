#pragma once
/**
 * @file PidController.h
 * @brief Дискретный ПИД-регулятор с защитой от насыщения.
 */

 /**
  * @class PidController
  * @brief Скоростной/инкрементный алгоритм цифрового ПИД-регулятора.
  */
class PidController {
private:
    double Kp;
    double Ki;
    double Kd;
    double dt;

    double minOut;
    double maxOut;

    double ePrev1 = 0.0;
    double ePrev2 = 0.0;
    double uPrev = 0.0;

public:
    /**
     * @brief Конструктор регулятора.
     * @param kp Пропорциональный коэффициент.
     * @param ki Интегральный коэффициент.
     * @param kd Дифференциальный коэффициент.
     * @param dtVal Период дискретизации.
     * @param minVal Минимальный уровень насыщения привода.
     * @param maxVal Максимальный уровень насыщения привода.
     */
    PidController(double kp, double ki, double kd, double dtVal, double minVal, double maxVal);

    /**
     * @brief Расчет управляющего сигнала.
     * @param target Заданное значение.
     * @param current Текущее значение выхода объекта.
     * @return Сигнал управления u(t).
     */
    double compute(double target, double current);

    /**
     * @brief Сброс предыстории регулятора.
     */
    void reset();
};