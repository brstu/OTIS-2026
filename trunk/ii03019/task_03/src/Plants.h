#pragma once
#include <cmath>

class IPlant {
public:
    virtual ~IPlant() = default;
    virtual double step(double u) = 0;
    virtual double GetY() const = 0;
};

class LinearPlant : public IPlant {
    double a, b1, b2, b3;
    double y = 0, u_prev1 = 0, u_prev2 = 0;
public:
    LinearPlant(double a, double b1, double b2, double b3)
        : a(a), b1(b1), b2(b2), b3(b3) {}

    double step(double u) override {
        double y_new = a * y + b1 * u + b2 * u_prev1 + b3 * u_prev2;
        u_prev2 = u_prev1;
        u_prev1 = u;
        y = y_new;
        return y;
    }
    double GetY() const override { return y; }
};

class NonLinearPlant : public IPlant {
    double a, b, c, d;
    double y = 0, y_prev = 0, u_prev = 0;
public:
    NonLinearPlant(double a, double b, double c, double d)
        : a(a), b(b), c(c), d(d) {}

    double step(double u) override {
        double y_new = a * y - b * y_prev * y_prev + c * u + d * std::sin(u_prev);
        y_prev = y;
        y = y_new;
        u_prev = u;
        return y;
    }
    double GetY() const override { return y; }
};

class DiffEqPlant : public IPlant {
    double b, dt;
    double y = 0;
public:
    DiffEqPlant(double b, double dt) : b(b), dt(dt) {}

    double step(double u) override {
        y += dt * b * std::sin(u);
        return y;
    }
    double GetY() const override { return y; }
};