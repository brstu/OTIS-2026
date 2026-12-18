#include "Model1_8.h"

Model1_8::Model1_8(double kA1, double kA2, double kB1, double kB2)
    : PlantModel(kA1, "Model 1.8 (Generalized Autoregressive Linear Model)"),
      kA1_(kA1),
      kA2_(kA2),
      kB1_(kB1),
      kB2_(kB2) {}

double Model1_8::advance(double uNow, double uPrev1, double) {
    const double nextY = kA1_ * prevY1_ + kA2_ * prevY2_ + kB1_ * uNow + kB2_ * uPrev1;
    prevY2_ = prevY1_;
    prevY1_ = nextY;
    return nextY;
}

void Model1_8::clearState() {
    prevY1_ = 0.0;
    prevY2_ = 0.0;
}