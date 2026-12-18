#pragma once

#include <string>

/**
 * @file PIDController.h
 * @brief Дискретный ПИД-регулятор в инкрементальной форме.
 */

/**
 * @brief Дискретный ПИД-регулятор с ограничением управляющего сигнала.
 *
 * Реализует инкрементальную (скоростную) форму закона регулирования:
 * @f[
 *   \Delta u(k) = K_p \bigl(e(k)-e(k-1)\bigr)
 *               + K_i e(k)\,\Delta t
 *               + \frac{K_d}{\Delta t}\bigl(e(k)-2e(k-1)+e(k-2)\bigr),
 * @f]
 * @f[
 *   u(k) = \operatorname{clamp}\bigl(u(k-1) + \Delta u(k),\, u_{\min},\, u_{\max}\bigr),
 * @f]
 * где @f$e(k) = w(k) - y(k)@f$ - ошибка регулирования, @f$\Delta t@f$ - шаг
 * квантования.
 *
 * Ограничение @f$u(k)@f$ одновременно выполняет роль **anti-windup**: в памяти
 * хранится уже ограниченное значение @f$u(k)@f$, поэтому при насыщении
 * исполнительного устройства интегральная составляющая не накапливается
 * сверх допустимого предела.
 *
 * Для вычисления очередного шага достаточно хранить только @f$u(k-1)@f$,
 * @f$e(k-1)@f$ и @f$e(k-2)@f$; история ошибки целиком не требуется.
 */
class PIDController {
public:
    /**
     * @brief Создать регулятор с заданными параметрами.
     * @param kp Пропорциональный коэффициент.
     * @param ki Интегральный коэффициент.
     * @param kd Дифференциальный коэффициент.
     * @param dt Шаг квантования, должен быть > 0.
     * @param uMin Нижняя граница управляющего сигнала.
     * @param uMax Верхняя граница управляющего сигнала.
     * @throws std::invalid_argument При некорректных параметрах.
     */
    PIDController(double kp, double ki, double kd, double dt,
                  double uMin, double uMax);

    /**
     * @brief Один шаг регулирования по заданию и выходу объекта.
     * @param setpoint Задание @f$w(k)@f$.
     * @param output Текущий выход объекта @f$y(k)@f$.
     * @return Управляющее воздействие @f$u(k)@f$ с учётом ограничений.
     */
    double step(double setpoint, double output);

    /**
     * @brief Один шаг регулирования по уже вычисленной ошибке.
     * @param error Ошибка @f$e(k)=w(k)-y(k)@f$.
     * @return Управляющее воздействие @f$u(k)@f$ с учётом ограничений.
     */
    double stepError(double error);

    /// Сбросить внутреннее состояние регулятора в начальное (нулевое).
    void reset();

    /// Изменить коэффициенты @f$K_p, K_i, K_d@f$ без сброса состояния.
    void setGains(double kp, double ki, double kd);

    /// Изменить границы управляющего сигнала.
    /// @throws std::invalid_argument Если @f$u_{min} \ge u_{max}@f$.
    void setLimits(double uMin, double uMax);

    /// Изменить шаг квантования.
    /// @throws std::invalid_argument Если @f$\Delta t \le 0@f$.
    void setDt(double dt);

    double kp() const { return kp_; }  ///< Пропорциональный коэффициент.
    double ki() const { return ki_; }  ///< Интегральный коэффициент.
    double kd() const { return kd_; }  ///< Дифференциальный коэффициент.
    double dt() const { return dt_; }  ///< Шаг квантования.
    double uMin() const { return uMin_; }  ///< Нижняя граница управления.
    double uMax() const { return uMax_; }  ///< Верхняя граница управления.

    /// Последнее вычисленное управляющее воздействие.
    double lastOutput() const { return uPrev_; }
    /// Последнее приращение @f$\Delta u@f$.
    double lastDelta() const { return lastDelta_; }
    /// Последняя ошибка @f$e(k)@f$.
    double lastError() const { return ePrev1_; }
    /// Было ли последнее управляющее воздействие ограничено сверху или снизу.
    bool saturated() const { return saturated_; }

    /// Установившиеся значения коэффициентов из инкрементальной формы.
    double q0() const;  ///< @f$q_0 = K_p + K_i\Delta t + K_d/\Delta t@f$.
    double q1() const;  ///< @f$q_1 = -K_p - 2K_d/\Delta t@f$.
    double q2() const;  ///< @f$q_2 = K_d/\Delta t@f$.

private:
    double kp_;      ///< Пропорциональный коэффициент.
    double ki_;      ///< Интегральный коэффициент.
    double kd_;      ///< Дифференциальный коэффициент.
    double dt_;      ///< Шаг квантования.
    double uMin_;    ///< Нижняя граница управления.
    double uMax_;    ///< Верхняя граница управления.
    double uPrev_ = 0.0;   ///< @f$u(k-1)@f$.
    double ePrev1_ = 0.0;  ///< @f$e(k-1)@f$.
    double ePrev2_ = 0.0;  ///< @f$e(k-2)@f$.
    double lastDelta_ = 0.0;  ///< Последнее приращение @f$\Delta u(k)@f$.
    bool saturated_ = false;  ///< Флаг насыщения на последнем шаге.

    /// Проверка конечности числа.
    static void validateFinite(double value, const std::string& name);
};
