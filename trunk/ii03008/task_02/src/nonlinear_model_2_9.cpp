#include "nonlinear_model_2_9.h"

#include <cmath>

NonlinearModel2_9::NonlinearModel2_9(double a, double b)
    : a_(a), b_(b) {}

double NonlinearModel2_9::step(double input) {
    const double input_sign =
        static_cast<double>(input > 0.0) - static_cast<double>(input < 0.0);
    const double transformed_input = std::sqrt(std::abs(input)) * input_sign;
    output_ = a_ * output_ + b_ * transformed_input;
    return output_;
}

void NonlinearModel2_9::reset() {
    output_ = 0.0;
}
