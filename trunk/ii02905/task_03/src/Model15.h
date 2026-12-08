
#pragma once

#include <vector>
#include "Model.h"

class Model15 : public Model
{
public:
    Model15(double initialValue, double coefficient1,
            double coefficient2, double inputCoefficient,
            int delay, int steps);

    double step(double input, int time) override;
    double getY() const override;

private:
    double calculateNextValue(double input, int time) const;

    double y;
    double a1;
    double a2;
    double b;
    int k;
    std::vector<double> history;
};
