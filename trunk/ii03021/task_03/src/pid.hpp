/**
 * @file pid.hpp
 * @brief Дискретный ПИД-регулятор (рекуррентная / скоростная форма).
 */
#pragma once

namespace pidlab {

/// Параметры ПИД-регулятора.
struct PidParams {
    double kp = 1.0;      ///< пропорциональный коэффициент Kp
    double ki = 0.0;      ///< интегральный коэффициент Ki
    double kd = 0.0;      ///< дифференциальный коэффициент Kd
    double dt = 1.0;      ///< шаг квантования, с
    double uMin = 0.0;    ///< нижний предел управляющего сигнала (актуатор)
    double uMax = 100.0;  ///< верхний предел управляющего сигнала (актуатор)
};

/**
 * @brief Дискретный ПИД-регулятор в рекуррентной форме.
 *
 * \f[
 *   \Delta u_k = K_p (e_k - e_{k-1}) + K_i e_k \Delta t
 *              + \frac{K_d}{\Delta t}(e_k - 2e_{k-1} + e_{k-2}),\qquad
 *   u_k = u_{k-1} + \Delta u_k
 * \f]
 *
 * Защита от насыщения интегратора (anti-windup): регулятор хранит только само
 * значение u, поэтому ограничение u в пределах [uMin, uMax] выполняется
 * непосредственно при накоплении, и «накрутка» интеграла невозможна.
 */
class PidController {
public:
    /// @param params параметры регулятора
    explicit PidController(const PidParams& params = {});

    /**
     * @brief Вычислить управляющее воздействие.
     * @param error текущая ошибка e_k = w_k - y_k
     * @return управляющее воздействие u_k, ограниченное [uMin, uMax]
     */
    double compute(double error);

    /// Обнулить внутреннее состояние (u, e_{k-1}, e_{k-2}).
    void reset();

    /// @return последнее вычисленное управляющее воздействие
    double output() const { return u_; }

    /// @return параметры регулятора
    const PidParams& params() const { return params_; }

private:
    PidParams params_;
    double u_ = 0.0;
    double e1_ = 0.0;  ///< e_{k-1}
    double e2_ = 0.0;  ///< e_{k-2}
};

}  // namespace pidlab
