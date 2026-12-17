#pragma once

#include <complex>
#include <vector>

#include "Model.h"

/**
 * @brief Model 3.9 — дифференциальное уравнение с ограниченной скоростью.
 *
 * dy/dt = b * tanh(u)
 * Решается явным методом Эйлера с шагом dt:
 *     y_{t+1} = y_t + dt * b * tanh(u_t)
 *
 * Уравнение не содержит y в правой части, поэтому собственных корней
 * характеристического уравнения нет: система нейтральна по выходу.
 */
class Model3_9 : public Model {
public:
    explicit Model3_9(double b = 1.0);

    void reset() override;
    double step(double u, double dt) override;
    std::string name() const override;
    std::string equation() const override;
    bool isStable() const override;
    double output() const override { return y_; }
    double steadyState(double u) const override;

    double b() const { return b_; }
    void setB(double b) { b_ = b; }

    /**
     * @brief Аналитическое решение при постоянном входе u и y(0) = 0.
     *
     * y(t) = b * tanh(u) * t.
     */
    double analyticSolution(double u, double t) const;

private:
    double b_;
    double y_ = 0.0;
};
