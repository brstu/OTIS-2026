#pragma once

#include "model.hpp"

class LinearModel19 final : public Model {
public:
    LinearModel19(double a1, double a2, double a3, double b1,
                  double y0, double yMinus1, double yMinus2);
    double step(double input) override;
    double output() const override;
    void reset() override;

private:
    double a1_;
    double a2_;
    double a3_;
    double b1_;
    double initialY_;
    double initialYMinus1_;
    double initialYMinus2_;
    double y_;
    double yMinus1_;
    double yMinus2_;
};

class NonlinearModel29 final : public Model {
public:
    NonlinearModel29(double a, double b, double initialY);
    double step(double input) override;
    double output() const override;
    void reset() override;

private:
    double a_;
    double b_;
    double initialY_;
    double y_;
};

class DiffEqModel39 final : public Model {
public:
    DiffEqModel39(double b, double dt, double initialY);
    double step(double input) override;
    double output() const override;
    void reset() override;

private:
    double b_;
    double dt_;
    double initialY_;
    double y_;
};
