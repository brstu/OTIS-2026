#include "diff_eq_3_9.h"

#include <cmath>

DiffEq3_9::DiffEq3_9(double b, double dt)
    : b_(b), dt_(dt) {}

double DiffEq3_9::step(double input) {
    const double state_derivative = b_ * std::tanh(input);
    output_ += dt_ * state_derivative;
    return output_;
}

void DiffEq3_9::reset() {
    output_ = 0.0;
}
