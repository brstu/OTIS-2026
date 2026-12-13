#pragma once

#include "Model.h"

class Model2_10 final : public Model {
private:
    double a;
    double b;
    double yInit;
    double yCurr;

public:
    Model2_10(double aVal, double bVal, double y0 = 0.0);

    double step(double u) override;
    void reset() override;
};