/**
 * @file Plant.h
 * @brief Объект управления: три модели из ЛР1 (вариант 17).
 */
#pragma once

/**
 * @class Plant
 * @brief Базовый абстрактный класс объекта управления.
 */
class Plant {
public:
    virtual ~Plant() = default;
    /// Один шаг моделирования.
    virtual double step(double u) = 0;
    /// Сброс состояния.
    virtual void reset() = 0;
    /// Имя модели для вывода.
    virtual const char* name() const = 0;
};

/**
 * @class LinearPlant
 * @brief Model 1.7 — система с многошаговой историей управления:
 * y_{τ+1} = a*y_τ + b1*u_τ + b2*u_{τ-1} + b3*u_{τ-2}.
 */
class LinearPlant : public Plant {
public:
    LinearPlant();
    double step(double u) override;
    void reset() override;
    const char* name() const override { return "Model 1.7 (Linear)"; }
private:
    double a_ = 0.7;
    double b1_ = 0.5;
    double b2_ = 0.2;
    double b3_ = 0.1;
    double y_ = 0.0;
    double u1_ = 0.0;
    double u2_ = 0.0;
};

/**
 * @class NonlinearPlant
 * @brief Model 2.1 — квадратичная обратная связь и гармоническое управление:
 * y_{τ+1} = a*y_τ - b*y_{τ-1}^2 + c*u_τ + d*sin(u_{τ-1}).
 */
class NonlinearPlant : public Plant {
public:
    NonlinearPlant();
    double step(double u) override;
    void reset() override;
    const char* name() const override { return "Model 2.1 (Nonlinear)"; }
private:
    double a_ = 0.8;
    double b_ = 0.1;
    double c_ = 0.3;
    double d_ = 0.2;
    double y_ = 0.0;
    double y1_ = 0.0;
    double u1_ = 0.0;
};

/**
 * @class ODEPlant
 * @brief Model 3.5 — гармоническая вынуждающая сила:
 * dy/dt = b*sin(u), метод Эйлера.
 */
class ODEPlant : public Plant {
public:
    explicit ODEPlant(double dt = 0.1);
    double step(double u) override;
    void reset() override;
    const char* name() const override { return "Model 3.5 (ODE)"; }
private:
    double dt_;
    double b_ = 1.0;
    double y_ = 0.0;
};
