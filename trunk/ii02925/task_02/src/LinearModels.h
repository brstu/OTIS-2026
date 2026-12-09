#pragma once

#include "Model.h"

class Model1_8 final : public Model {
private:
    double a1;
    double a2;
    double b1;
    double b2;
    double yInit;
    double yCurr;
    double yPrev;
    double uPrev = 0.0;

public:
    Model1_8(double a1Val, double a2Val, double b1Val, double b2Val, double y0 = 0.0);

    double step(double u) override;
    void reset() override;
};