#pragma once
#include "Model.h"

class Model3_2 final : public PlantModel {
public:
    explicit Model3_2(double kB);

    double advance(double uNow, double uPrev1, double uPrev2) override;
    void clearState() override;

private:
    double kB_;
    double stateY_ = 0.0;
};