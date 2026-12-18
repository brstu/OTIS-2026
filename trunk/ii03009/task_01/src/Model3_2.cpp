#include "Model3_2.h"

Model3_2::Model3_2(double kB)
    : PlantModel(0.0, "Model 3.2 (Pure Constant Input Drive)"),
      kB_(kB) {}

double Model3_2::advance(double uNow, double, double) {
    stateY_ += kB_ * uNow;
    return stateY_;
}

void Model3_2::clearState() {
    stateY_ = 0.0;
}