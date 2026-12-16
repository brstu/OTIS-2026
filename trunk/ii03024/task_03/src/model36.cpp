/**
 * @file model36.cpp
 * @brief Реализация методов дифференциальной модели Model 3.6.
 * @author Стельмашук А. К. (ii03024)
 * @date 2026
 */

#include "model36.h"

Model36::Model36(double a, double b, double y0) : a(a), b(b) {
    y = y0;
}

std::string Model36::getName() const {
    return "Model 3.6 - Differential System";
}

void Model36::reset(double y0) {
    y = y0;
}

double Model36::nextStep(double u, double dt) {
    double dy = a * (y * y * y) + b * u;
    y = y + dt * dy;
    return y;
}
