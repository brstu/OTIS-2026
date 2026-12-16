/**
 * @file PidController.h
 * @brief Дискретный ПИД-регулятор в рекуррентной (скоростной) форме.
 *
 * Рекуррентный закон управления (методические указания, стр. 24-25):
 *   u(k) = u(k-1) + q0 * e(k) + q1 * e(k-1) + q2 * e(k-2),
 *
 * где параметры дискретного регулятора вычисляются из классических параметров
 * (K - коэффициент передачи, T - постоянная интегрирования, T_D - постоянная
 * дифференцирования, T_0 - шаг дискретизации):
 *   q0 = K * (1 + T_D / T_0),
 *   q1 = -K * (1 + 2 * T_D / T_0 - T_0 / T),
 *   q2 = K * (T_D / T_0).
 */
#pragma once

#include <limits>

#include "IController.h"

/// Параметры дискретного ПИД-регулятора.
struct PidParams {
    double kp = 0.0;  ///< Пропорциональный коэффициент K
    double ki = 0.0;  ///< Интегральный коэффициент Ki = K / T
    double kd = 0.0;  ///< Дифференциальный коэффициент Kd = K * T_D
    double dt = 1.0;  ///< Шаг дискретизации T_0 (> 0), с

    /// Ограничения выходного сигнала (антинасыщение интегратора).
    double uMin = -std::numeric_limits<double>::infinity();
    double uMax = std::numeric_limits<double>::infinity();
};

/// Коэффициенты q0, q1, q2 рекуррентного разностного уравнения.
struct RecurrentCoeffs {
    double q0 = 0.0;
    double q1 = 0.0;
    double q2 = 0.0;
};

/// Рекуррентный дискретный ПИД-регулятор.
class PidController final : public IController {
public:
    /**
     * @brief Создаёт регулятор по коэффициентам (Kp, Ki, Kd) и шагу dt.
     * @throws std::invalid_argument если dt <= 0 или коэффициенты не конечны, или uMin > uMax.
     */
    explicit PidController(const PidParams& params);

    /**
     * @brief Создаёт регулятор по классическим параметрам (K, T, T_D, T_0).
     *
     * Если T == 0 или бесконечность - интегральная составляющая отключена (Ki = 0).
     *
     * @param k   коэффициент передачи K
     * @param ti  постоянная интегрирования T (>= 0; 0 - без И-части)
     * @param td  постоянная дифференцирования T_D (>= 0)
     * @param dt  шаг дискретизации T_0 (> 0)
     */
    static PidParams fromClassical(double k, double ti, double td, double dt,
                                   double uMin = -std::numeric_limits<double>::infinity(),
                                   double uMax = std::numeric_limits<double>::infinity());

    /**
     * @brief Вычисляет управляющее воздействие u(k) по текущему рассогласованию e(k).
     *
     * На первом шаге после создания или reset() история ошибок принимается нулевой,
     * а предыдущее управление u(-1) = 0, что даёт u(0) = q0 * e(0).
     *
     * @throws std::invalid_argument если error не является конечным числом.
     */
    double compute(double error) override;

    /// Сбрасывает внутреннее состояние регулятора (u(k-1), e(k-1), e(k-2)).
    void reset() override;

    const PidParams& params() const noexcept { return params_; }
    const RecurrentCoeffs& coeffs() const noexcept { return coeffs_; }
    double lastOutput() const noexcept { return uPrev_; }

private:
    PidParams params_;
    RecurrentCoeffs coeffs_;
    double uPrev_ = 0.0;
    double ePrev1_ = 0.0;
    double ePrev2_ = 0.0;
};