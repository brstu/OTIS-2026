/**
 * @file pid_controller.h
 * @brief Дискретный рекуррентный (инкрементный) ПИД-регулятор с ограничением выхода (Anti-windup).
 * @details Реализует вычисление приращения управляющего воздействия по трём последним отсчётам
 *          ошибки регулирования и ограничивает выходной сигнал заданным диапазоном.
 * @author Стельмашук А. К. (ii03024)
 * @date 2026
 */

#ifndef PID_CONTROLLER_H
#define PID_CONTROLLER_H

#include <algorithm>

/**
 * @class PIDController
 * @brief Реализует дискретный алгоритм ПИД-регулирования в инкрементной форме.
 *
 * Закон управления:
 * \f$ \Delta u(\tau) = K_p (e(\tau) - e(\tau-1)) + K_i e(\tau) \Delta t + \frac{K_d}{\Delta t} (e(\tau) - 2e(\tau-1) + e(\tau-2)) \f$
 * \f$ u(\tau) = \operatorname{clamp}(u(\tau-1) + \Delta u(\tau), u_{\min}, u_{\max}) \f$
 */
class PIDController {
private:
    double kp;            ///< Пропорциональный коэффициент усиления (Kp).
    double ki;            ///< Интегральный коэффициент усиления (Ki).
    double kd;            ///< Дифференциальный коэффициент усиления (Kd).
    double dt;            ///< Шаг квантования по времени (dt > 0).
    double u_min;         ///< Нижний предел насыщения управляющего сигнала.
    double u_max;         ///< Верхний предел насыщения управляющего сигнала.

    double u_prev = 0.0;  ///< Предыдущее значение управляющего сигнала u(t-1).
    double e_prev1 = 0.0; ///< Ошибка регулирования на предыдущем шаге e(t-1).
    double e_prev2 = 0.0; ///< Ошибка регулирования два шага назад e(t-2).

public:
    /**
     * @brief Конструктор ПИД-регулятора с проверкой корректности параметров.
     * @param kp Пропорциональный коэффициент.
     * @param ki Интегральный коэффициент.
     * @param kd Дифференциальный коэффициент.
     * @param dt Шаг квантования по времени (должен быть строго больше 0).
     * @param u_min Минимально допустимое управляющее воздействие.
     * @param u_max Максимально допустимое управляющее воздействие.
     * @throw std::invalid_argument Если @p dt <= 0.0 или @p u_min > @p u_max.
     */
    PIDController(double kp, double ki, double kd, double dt = 0.1,
                  double u_min = -100.0, double u_max = 100.0);

    /**
     * @brief Вычисляет управляющее воздействие на текущем шаге дискретизации.
     * @param setpoint Заданное значение регулируемой величины (уставка) w(t).
     * @param measured Текущее измеренное значение выхода объекта y(t).
     * @return Ограниченное управляющее воздействие u(t) в пределах [u_min, u_max].
     */
    double compute(double setpoint, double measured);

    /**
     * @brief Сбрасывает внутреннюю память регулятора (управление и историю ошибок) в 0.0.
     */
    void reset();

    /**
     * @brief Обновляет коэффициенты настройки ПИД-регулятора.
     * @param new_kp Новый пропорциональный коэффициент Kp.
     * @param new_ki Новый интегральный коэффициент Ki.
     * @param new_kd Новый дифференциальный коэффициент Kd.
     */
    void setGains(double new_kp, double new_ki, double new_kd);

    /**
     * @brief Устанавливает пределы насыщения выходного сигнала (защита от интегрального насыщения).
     * @param min_val Новая нижняя граница u_min.
     * @param max_val Новая верхняя граница u_max.
     * @throw std::invalid_argument Если @p min_val > @p max_val.
     */
    void setLimits(double min_val, double max_val);

    /**
     * @brief Возвращает последнее вычисленное управляющее воздействие.
     * @return Значение u_prev.
     */
    double getLastControl() const { return u_prev; }
};

#endif // PID_CONTROLLER_H
