#include "Plant.h"
#include <cmath>

LinearPlant::LinearPlant() = default;

double LinearPlant::step(double u) {
    // Model 1.7: y_{τ+1} = a*y_τ + b1*u_τ + b2*u_{τ-1} + b3*u_{τ-2}
    const double yNext = a_ * y_ + b1_ * u + b2_ * u1_ + b3_ * u2_;
    u2_ = u1_;
    u1_ = u;
    y_ = yNext;
    return y_;
}

void LinearPlant::reset() {
    y_ = 0.0;
    u1_ = 0.0;
    u2_ = 0.0;
}

NonlinearPlant::NonlinearPlant() = default;

double NonlinearPlant::step(double u) {
    // Model 2.1: y_{τ+1} = a*y_τ - b*y_{τ-1}^2 + c*u_τ + d*sin(u_{τ-1})
    const double yNext = a_ * y_ - b_ * y1_ * y1_
                       + c_ * u + d_ * std::sin(u1_);
    y1_ = y_;
    u1_ = u;
    y_ = yNext;
    return y_;
}

void NonlinearPlant::reset() {
    y_ = 0.0;
    y1_ = 0.0;
    u1_ = 0.0;
}

ODEPlant::ODEPlant(double dt) : dt_(dt) {}

double ODEPlant::step(double u) {
    y_ += dt_ * b_ * std::sin(u);
    return y_;
}

void ODEPlant::reset() { y_ = 0.0; }
