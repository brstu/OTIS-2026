/**
 * @file model11.cpp
 * @brief Реализация методов линейной динамической модели Model 1.1.
 * @author Стельмашук А. К. (ii03024)
 * @date 2026
 */

#include "model11.h"

Model11::Model11(double a, double b, double y0) : a(a), b(b) {
    setOutput(y0);
}

std::string Model11::getName() const {
    return "Model 1.1 - Linear System";
}

void Model11::reset(double y0) {
    setOutput(y0);
}

double Model11::nextStep(double u, double dt) {
    (void)dt;
    double next_y = a * getOutput() + b * u;
    setOutput(next_y);
    return next_y;
}
