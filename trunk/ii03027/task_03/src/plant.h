#pragma once
#include <cmath>

/**
 * @brief Базовый интерфейс объекта управления.
 */
class Plant {
public:
    virtual ~Plant() = default;
    /**
     * @brief Шаг симуляции объекта.
     * @param u Управляющее воздействие.
     * @param dt Шаг квантования по времени.
     * @return Новое значение выходной переменной.
     */
    virtual double update(double u, double dt) = 0;
};

/**
 * @brief Линейная модель 1.3: y(t+1) = a1*y(t) + a2*y(t-1) + b*u(t)
 */
class Model1_3 : public Plant {
private:
    double a1 = 0.8;
    double a2 = 0.1;
    double b = 0.5; 
    double y_t = 0.0;
    double y_t_minus_1 = 0.0;
public:
    double update(double u, double dt) override;
};

/**
 * @brief Нелинейная модель 2.10: y(t+1) = a*tanh(y(t)) + b*u(t)^3
 */
class Model2_10 : public Plant {
private:
    double a = 1.0;
    double b = 0.1;
    double y_t = 0.0;
public:
    double update(double u, double dt) override;
};

/**
 * @brief Дифференциальное уравнение 3.2: dy/dt = b*u (Метод Эйлера)
 */
class Model3_2 : public Plant {
private:
    double b = 0.5;
    double y_t = 0.0;
public:
    double update(double u, double dt) override;
};