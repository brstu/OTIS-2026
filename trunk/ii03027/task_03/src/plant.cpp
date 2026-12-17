#include "plant.h"

double Model1_3::update(double u, double dt) {
    double y_next = a1 * y_t + a2 * y_t_minus_1 + b * u;
    y_t_minus_1 = y_t;
    y_t = y_next;
    return y_t;
}

double Model2_10::update(double u, double dt) {
    y_t = a * std::tanh(y_t) + b * std::pow(u, 3);
    return y_t;
}

double Model3_2::update(double u, double dt) {
    y_t = y_t + dt * (b * u);
    return y_t;
}