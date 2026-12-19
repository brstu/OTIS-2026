#include "Models.h"
#include <stdexcept>

namespace otis14 {
Model1_3::Model1_3(double first, double second, double gain, double initial)
    : Model(initial), a1(first), a2(second), b(gain), previous(initial) {}

double Model1_3::computeStep(double u) {
    const double y = value();
    const double next = a1 * y + a2 * previous + b * u;
    previous = y;
    setValue(next);
    return next;
}

void Model1_3::resetState() {
    Model::resetState();
    previous = value();  // As in task_01, y[-1] = y[0].
}

Model2_7::Model2_7(double factor, double gain, double threshold, double initial)
    : Model(initial), a(factor), b(gain), eps(threshold) {
    if (eps < 0) {
        throw std::invalid_argument("eps must be non-negative");
    }
}

double Model2_7::computeStep(double u) {
    // Inside the closed band the previous output determines the sign.
    const double y = value();
    const bool positive = u > eps || (u >= -eps && y > 0);
    setValue(a * y + (positive ? b : -b));
    return value();
}

Model3_1::Model3_1(double rate, double step, double initial)
    : Model(initial), a(rate), dt(step) {
    if (dt <= 0) {
        throw std::invalid_argument("dt must be positive");
    }
}

double Model3_1::computeStep(double) {
    const double y = value();
    setValue(y - dt * a * y);
    return value();
}
}
