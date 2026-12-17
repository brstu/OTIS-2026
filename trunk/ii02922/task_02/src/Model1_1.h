#pragma once

#include <complex>
#include <vector>

#include "Model.h"

/**
 * @brief Model 1.1 — линейная инерционная система первого порядка.
 *
 * y_{t+1} = a * y_t + b * u_t
 *
 * Характеристическое уравнение z - a = 0, корень z = a.
 * Дискретная система устойчива при |a| < 1.
 */
class Model1_1 : public Model {
public:
    explicit Model1_1(double a = 0.8, double b = 1.0);

    void reset() override;
    double step(double u, double dt) override;
    std::string name() const override;
    std::string equation() const override;
    bool isStable() const override;
    double characteristicRoot() const override;
    std::vector<std::complex<double>> characteristicRoots() const override;
    bool hasStabilityAnalysis() const override { return true; }
    double output() const override { return y_; }
    double steadyState(double u) const override;

    double a() const { return a_; }
    double b() const { return b_; }
    void setA(double a) { a_ = a; }
    void setB(double b) { b_ = b; }

    /**
     * @brief Аналитический отклик на ступеньку u0 для шага n.
     *
     * y_n = b*u0 * (1 - a^n) / (1 - a)   при a != 1,
     * y_n = b*u0 * n                     при a == 1.
     */
    double analyticStepResponse(int n, double u0) const;

private:
    double a_;
    double b_;
    double y_ = 0.0;
};
