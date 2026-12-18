#include "Model2_10.h"
#include <cmath>

Model2_10::Model2_10(double kA, double kB)
    : PlantModel(kA, "Model 2.10 (Hyperbolic Tangent Smoothing)"),
      kB_(kB) {}

double Model2_10::advance(double uNow, double, double) {
    const double uCubed = uNow * uNow * uNow;
    const double nextY = readA() * std::tanh(lastY_) + kB_ * uCubed;
    lastY_ = nextY;
    return nextY;
}

void Model2_10::clearState() {
    lastY_ = 0.0;
}