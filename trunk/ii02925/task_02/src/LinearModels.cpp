#include "LinearModels.h"

#include <cmath>
#include <stdexcept>

Model1_8::Model1_8(double a1Val, double a2Val, double b1Val, double b2Val, double y0)
    : Model("Model 1.8"),
      a1(a1Val),
      a2(a2Val),
      b1(b1Val),
      b2(b2Val),
      yInit(y0),
      yCurr(y0),
      yPrev(y0) {
    if (!std::isfinite(a1) || !std::isfinite(a2) ||
        !std::isfinite(b1) || !std::isfinite(b2) || !std::isfinite(yInit)) {
        throw std::invalid_argument("Model 1.8 parameters must be finite numbers.");
    }
}

double Model1_8::step(double u) {
    if (!std::isfinite(u)) {
        throw std::invalid_argument("Input signal u must be a finite number.");
    }
    double yNext = a1 * yCurr + a2 * yPrev + b1 * u + b2 * uPrev;
    yPrev = yCurr;
    yCurr = yNext;
    uPrev = u;
    return yNext;
}

void Model1_8::reset() {
    yCurr = yInit;
    yPrev = yInit;
    uPrev = 0.0;
}