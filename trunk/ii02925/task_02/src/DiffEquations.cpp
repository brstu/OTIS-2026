#include "DiffEquations.h"

#include <cmath>
#include <stdexcept>

Model3_2::Model3_2(double bVal, double dtVal, double y0)
    : Model("Model 3.2"),
      b(bVal),
      dt(dtVal),
      yInit(y0),
      yCurr(y0) {
    if (!std::isfinite(b) || !std::isfinite(dt) || !std::isfinite(yInit)) {
        throw std::invalid_argument("Model 3.2 parameters must be finite numbers.");
    }
    if (dt <= 0.0) {
        throw std::invalid_argument("Time step dt must be strictly positive.");
    }
}

double Model3_2::step(double u) {
    if (!std::isfinite(u)) {
        throw std::invalid_argument("Input signal u must be a finite number.");
    }
    yCurr += dt * b * u;
    return yCurr;
}

void Model3_2::reset() {
    yCurr = yInit;
}