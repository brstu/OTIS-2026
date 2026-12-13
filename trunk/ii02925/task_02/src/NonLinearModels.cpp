#include "NonLinearModels.h"

#include <cmath>
#include <stdexcept>

Model2_10::Model2_10(double aVal, double bVal, double y0)
    : Model("Model 2.10"),
      a(aVal),
      b(bVal),
      yInit(y0),
      yCurr(y0) {
    if (!std::isfinite(a) || !std::isfinite(b) || !std::isfinite(yInit)) {
        throw std::invalid_argument("Model 2.10 parameters must be finite numbers.");
    }
}

double Model2_10::step(double u) {
    if (!std::isfinite(u)) {
        throw std::invalid_argument("Input signal u must be a finite number.");
    }
    double yNext = a * std::tanh(yCurr) + b * u * u * u;
    yCurr = yNext;
    return yNext;
}

void Model2_10::reset() {
    yCurr = yInit;
}