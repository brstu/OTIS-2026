#include "models.hpp"

#include <cmath>

LinearModel19::LinearModel19(double a1, double a2, double a3, double b1,
                             double y0, double yMinus1, double yMinus2)
    : a1_(a1), a2_(a2), a3_(a3), b1_(b1), initialY_(y0),
      initialYMinus1_(yMinus1), initialYMinus2_(yMinus2),
      y_(y0), yMinus1_(yMinus1), yMinus2_(yMinus2) {}

double LinearModel19::step(double input) {
    const double nextY = a1_ * y_ + a2_ * yMinus1_ + a3_ * yMinus2_
                       + b1_ * input;
    yMinus2_ = yMinus1_;
    yMinus1_ = y_;
    y_ = nextY;
    return y_;
}

double LinearModel19::output() const {
    return y_;
}

void LinearModel19::reset() {
    y_ = initialY_;
    yMinus1_ = initialYMinus1_;
    yMinus2_ = initialYMinus2_;
}

NonlinearModel29::NonlinearModel29(double a, double b, double initialY)
    : a_(a), b_(b), initialY_(initialY), y_(initialY) {}

double NonlinearModel29::step(double input) {
    const double sign = static_cast<double>(input > 0.0)
                      - static_cast<double>(input < 0.0);
    y_ = a_ * y_ + b_ * std::sqrt(std::abs(input)) * sign;
    return y_;
}

double NonlinearModel29::output() const {
    return y_;
}

void NonlinearModel29::reset() {
    y_ = initialY_;
}

DiffEqModel39::DiffEqModel39(double b, double dt, double initialY)
    : b_(b), dt_(dt), initialY_(initialY), y_(initialY) {}

double DiffEqModel39::step(double input) {
    y_ += dt_ * b_ * std::tanh(input);
    return y_;
}

double DiffEqModel39::output() const {
    return y_;
}

void DiffEqModel39::reset() {
    y_ = initialY_;
}
