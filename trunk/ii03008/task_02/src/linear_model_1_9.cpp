#include "linear_model_1_9.h"

LinearModel1_9::LinearModel1_9(double a1, double a2, double a3, double b1)
    : a1_(a1), a2_(a2), a3_(a3), b1_(b1) {}

double LinearModel1_9::step(double input) {
    const double next_output =
        a1_ * output_ + a2_ * previous_output_1_ + a3_ * previous_output_2_ + b1_ * input;
    previous_output_2_ = previous_output_1_;
    previous_output_1_ = output_;
    output_ = next_output;
    return output_;
}

void LinearModel1_9::reset() {
    output_ = 0.0;
    previous_output_1_ = 0.0;
    previous_output_2_ = 0.0;
}
