#pragma once

#include "Model.h"

class Model3_2 final : public Model {
private:
    double b;
    double dt;
    double yInit;
    double yCurr;

public:
    Model3_2(double bVal, double dtVal, double y0 = 0.0);

    double step(double u) override;
    void reset() override;
};