#pragma once

#include <algorithm>
#include <cmath>

/**
 * @file PidController.h
 * @brief Дискретный ПИД-регулятор с ограничением управляющего сигнала и anti-windup.
 */

/**
 * @brief Реализует дискретный инкрементный ПИД-регулятор для систем автоматического управления.
 *
 * Управляющее воздействие вычисляется на каждом шаге дискретизации dt
 * по ошибке регулирования e_t = w_t - y_t с защитой от насыщения актуатора
 * (anti-windup) и ограничением выходного сигнала диапазоном [u_min, u_max].
 */
class PidController {
public:
  /**
   * @brief Конструктор дискретного ПИД-регулятора.
   * @param kp Пропорциональный коэффициент Kp.
   * @param ki Интегральный коэффициент Ki.
   * @param kd Дифференциальный коэффициент Kd.
   * @param dt Шаг квантования по времени dt.
   * @param u_min Минимально допустимое управляющее воздействие u_min.
   * @param u_max Максимально допустимое управляющее воздействие u_max.
   */
  PidController(double kp, double ki, double kd, double dt,
                double u_min = -100.0, double u_max = 100.0)
      : kp_(kp), ki_(ki), kd_(kd), dt_(dt), u_min_(u_min), u_max_(u_max) {
    reset();
  }

  /**
   * @brief Сбрасывает накопленные ошибки и предыдущее управляющее воздействие.
   */
  void reset() {
    prev_u_ = 0.0;
    last_error_ = 0.0;
    e1_ = 0.0;
    e2_ = 0.0;
    integral_sum_ = 0.0;
  }

  /**
   * @brief Вычисляет управляющее воздействие на текущем такте.
   * @param setpoint Заданное значение температуры w_t.
   * @param measured Текущее измеренное значение выхода объекта y_t.
   * @return Ограниченное управляющее воздействие u_t.
   */
  double compute(double setpoint, double measured) {
    double e = setpoint - measured;

    double delta_p = kp_ * (e - e1_);
    double delta_i_raw = ki_ * e * dt_;
    double delta_d = 0.0;
    if (dt_ > 0.0) {
      delta_d = (kd_ / dt_) * (e - 2.0 * e1_ + e2_);
    }

    double raw_u = prev_u_ + delta_p + delta_i_raw + delta_d;
    double clamped_u = std::clamp(raw_u, u_min_, u_max_);

    // Anti-windup: корректируем интегральную сумму при ограничении выхода актуатора
    if (raw_u > u_max_) {
      double allowed_i = std::max(0.0, u_max_ - (prev_u_ + delta_p + delta_d));
      integral_sum_ += allowed_i;
    } else if (raw_u < u_min_) {
      double allowed_i = std::min(0.0, u_min_ - (prev_u_ + delta_p + delta_d));
      integral_sum_ += allowed_i;
    } else {
      integral_sum_ += delta_i_raw;
    }

    e2_ = e1_;
    e1_ = e;
    last_error_ = e;
    prev_u_ = clamped_u;
    return clamped_u;
  }

  /**
   * @brief Возвращает последнюю вычисленную ошибку регулирования e_t.
   * @return Ошибка регулирования.
   */
  double getLastError() const { return last_error_; }

  /**
   * @brief Возвращает текущее значение управляющего воздействия u_t.
   * @return Управляющее воздействие.
   */
  double getCurrentOutput() const { return prev_u_; }

private:
  double kp_;
  double ki_;
  double kd_;
  double dt_;
  double u_min_;
  double u_max_;

  double prev_u_;
  double last_error_;
  double e1_;
  double e2_;
  double integral_sum_;
};