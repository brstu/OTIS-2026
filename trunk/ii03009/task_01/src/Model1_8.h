#pragma once
#include "Model.h"

class Model1_8 final : public PlantModel {
public:
    Model1_8(double kA1, double kA2, double kB1, double kB2);

    double advance(double uNow, double uPrev1, double uPrev2) override;
    void clearState() override;

private:
    double kA1_;
    double kA2_;
    double kB1_;
    double kB2_;
    double prevY1_ = 0.0;
    double prevY2_ = 0.0;
};