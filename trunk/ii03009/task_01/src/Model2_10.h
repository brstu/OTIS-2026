#pragma once
#include "Model.h"

class Model2_10 final : public PlantModel {
public:
    Model2_10(double kA, double kB);

    double advance(double uNow, double uPrev1, double uPrev2) override;
    void clearState() override;

private:
    double kB_;
    double lastY_ = 0.0;
};