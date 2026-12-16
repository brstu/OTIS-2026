/**
 * @file model28.cpp
 * @brief Реализация методов нелинейной модели Model 2.8.
 * @author Стельмашук А. К. (ii03024)
 * @date 2026
 */

#include "model28.h"
#include <cmath>

Model28::Model28(double a, double b, double c, double y0) : a(a), b(b), c(c), y_prev(y0) {
    y = y0;
}

std::string Model28::getName() const {
    return "Model 2.8 - Nonlinear System";
}

void Model28::reset(double y0) {
    y = y0;
    y_prev = y0;
}

double Model28::nextStep(double u, double dt) {
    (void)dt;
    double y_next = a * y * (1.0 - y) + b * u + c * std::sin(y_prev * u);
    y_prev = y;
    y = y_next;
    return y;
}
