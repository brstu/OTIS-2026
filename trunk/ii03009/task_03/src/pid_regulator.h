#pragma once

/// @file pid_regulator.h
/// @brief Позиционный ПИД-регулятор с ограничением выходного сигнала.

/// @class PidRegulator
/// @brief Реализует дискретный позиционный ПИД-закон управления:
/// u(t) = Kp * e(t) + Ki * sum(e * dt) + Kd * (e(t) - e(t-1)) / dt.
class PidRegulator {
private:
    double kp_;
    double ki_;
    double kd_;
    double dt_;
    double uMin_;
    double uMax_;
    double integral_ = 0.0;
    double ePrev_    = 0.0;
    bool   hasPrev_  = false;

public:
    /// @brief Конструктор ПИД-регулятора.
    /// @param kp Пропорциональный коэффициент.
    /// @param ki Интегральный коэффициент.
    /// @param kd Дифференциальный коэффициент.
    /// @param dt Шаг квантования по времени.
    /// @param uMin Нижний предел управляющего воздействия.
    /// @param uMax Верхний предел управляющего воздействия.
    PidRegulator(double kp, double ki, double kd, double dt, double uMin, double uMax)
        : kp_(kp), ki_(ki), kd_(kd), dt_(dt), uMin_(uMin), uMax_(uMax) {}

    /// @brief Вычисляет управляющее воздействие на текущем такте.
    /// @param w Заданное значение (уставка).
    /// @param y Текущий выход объекта управления.
    /// @return Управляющий сигнал u(t), ограниченный диапазоном [uMin, uMax].
    double compute(double w, double y) {
        const double e = w - y;
        integral_ += e * dt_;
        const double derivative = hasPrev_ ? (e - ePrev_) / dt_ : 0.0;

        double u = kp_ * e + ki_ * integral_ + kd_ * derivative;
        if (u > uMax_) u = uMax_;
        else if (u < uMin_) u = uMin_;

        ePrev_ = e;
        hasPrev_ = true;
        return u;
    }

    /// @brief Сбрасывает внутреннее состояние регулятора (интеграл и прошлую ошибку).
    void reset() {
        integral_ = 0.0;
        ePrev_ = 0.0;
        hasPrev_ = false;
    }
};