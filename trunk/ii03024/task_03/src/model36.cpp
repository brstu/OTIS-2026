/**
 * @file model36.cpp
 * @brief Реализация методов дифференциальной модели Model 3.6.
 * @author Стельмашук А. К. (ii03024)
 * @date 2026
 */

#include "model36.h"

Model36::Model36(double a, double b, double y0) : a(a), b(b) {
    setOutput(y0);
}

std::string Model36::getName() const {
    return "Model 3.6 - Differential System";
}

void Model36::reset(double y0) {
    setOutput(y0);
}

double Model36::nextStep(double u, double dt) {
    double curr_y = getOutput();
    double dy = a * (curr_y * curr_y * curr_y) + b * u;
    double next_y = curr_y + dt * dy;
    setOutput(next_y);
    return next_y;
}
