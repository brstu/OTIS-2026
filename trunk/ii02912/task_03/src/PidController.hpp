/**
 * @file PidController.hpp
 * @brief Дискретный ПИД-регулятор в рекуррентной (инкрементной) форме.
 */
#pragma once

#include <algorithm>

/**
 * @brief Дискретный ПИД-регулятор (алгоритм скорости).
 *
 * Закон управления:
 * @f[ u_\tau = u_{\tau-1} + \Delta u_\tau, @f]
 * @f[ \Delta u_\tau = K_p (e_\tau - e_{\tau-1}) + K_i e_\tau \Delta t
 *     + \frac{K_d}{\Delta t}(e_\tau - 2 e_{\tau-1} + e_{\tau-2}). @f]
 *
 * Выход ограничивается диапазоном [uMin, uMax]. Так как в следующем шаге
 * используется уже ограниченное u(τ-1), интегральная составляющая не «накручивается»
 * (anti-windup).
 */
class PidController {
public:
    /**
     * @param kp   Пропорциональный коэффициент K_p.
     * @param ki   Интегральный коэффициент K_i.
     * @param kd   Дифференциальный коэффициент K_d.
     * @param dt   Шаг квантования Δt (> 0).
     * @param uMin Нижний предел управляющего сигнала.
     * @param uMax Верхний предел управляющего сигнала.
     */
    PidController(double kp, double ki, double kd, double dt = 1.0,
                  double uMin = 0.0, double uMax = 100.0)
        : kp_(kp), ki_(ki), kd_(kd), dt_(dt > 0.0 ? dt : 1.0),
          uMin_(std::min(uMin, uMax)), uMax_(std::max(uMin, uMax)) {}

    /**
     * @brief Вычислить управляющее воздействие для текущей ошибки.
     * @param e Ошибка регулирования e(τ) = w − y(τ).
     * @return Управляющий сигнал u(τ) с учётом ограничений.
     */
    double compute(double e) {
        const double du = kp_ * (e - e1_)
                        + ki_ * e * dt_
                        + kd_ / dt_ * (e - 2.0 * e1_ + e2_);
        u_ = std::clamp(u_ + du, uMin_, uMax_);
        e2_ = e1_;
        e1_ = e;
        return u_;
    }

    /** @brief Сбросить память регулятора (u(τ-1) = u0, e(τ-1) = e(τ-2) = 0). */
    void reset(double u0 = 0.0) {
        u_ = u0;
        e1_ = 0.0;
        e2_ = 0.0;
    }

    /** @brief Последнее выданное значение u. */
    double u() const { return u_; }
    double kp() const { return kp_; }
    double ki() const { return ki_; }
    double kd() const { return kd_; }
    double dt() const { return dt_; }
    double uMin() const { return uMin_; }
    double uMax() const { return uMax_; }

private:
    double kp_;
    double ki_;
    double kd_;
    double dt_;
    double uMin_;
    double uMax_;
    double u_ = 0.0;    ///< u(τ-1)
    double e1_ = 0.0;   ///< e(τ-1)
    double e2_ = 0.0;   ///< e(τ-2)
};
