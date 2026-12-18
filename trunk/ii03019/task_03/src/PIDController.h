#pragma once

/**
 * @file PIDController.h
 * @brief Реализация дискретного ПИД-регулятора.
 */

/**
 * @brief Дискретный ПИД-регулятор с инкрементной формой и ограничением сигнала.
 */
class PIDController {
private:
    double Kp, Ki, Kd;
    double dt;
    double u_min, u_max;
    
    double u_prev = 0.0;
    double e_prev1 = 0.0;
    double e_prev2 = 0.0;

public:
    /**
     * @brief Конструктор.
     * @param kp Пропорциональный коэффициент.
     * @param ki Интегральный коэффициент.
     * @param kd Дифференциальный коэффициент.
     * @param dt Шаг квантования.
     * @param u_min Нижний предел актуатора.
     * @param u_max Верхний предел актуатора.
     */
    PIDController(double kp, double ki, double kd, double dt, double u_min, double u_max)
        : Kp(kp), Ki(ki), Kd(kd), dt(dt), u_min(u_min), u_max(u_max) {}

    /**
     * @brief Вычисление управляющего воздействия.
     * @param w Задание (уставка).
     * @param y Текущее значение.
     * @return Ограниченное управляющее воздействие.
     */
    double calculate(double w, double y) {
        double e = w - y;
        double delta_u = Kp * (e - e_prev1) 
                       + Ki * e * dt 
                       + (Kd / dt) * (e - 2.0 * e_prev1 + e_prev2);
        double u = u_prev + delta_u;
        
        if (u > u_max) u = u_max;
        else if (u < u_min) u = u_min;

        e_prev2 = e_prev1;
        e_prev1 = e;
        u_prev = u;
        
        return u;
    }

    /** @brief Сброс состояния регулятора в начальное. */
    void reset() {
        u_prev = 0.0;
        e_prev1 = 0.0;
        e_prev2 = 0.0;
    }
};