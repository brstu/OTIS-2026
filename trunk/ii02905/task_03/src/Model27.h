
#pragma once

#include "Model.h"

class Model27 : public Model
{
public:
    Model27(double initialValue, double multiplier,
            double inputGain, double deadZone);

    double step(double input, int time) override;
    double getY() const override;

private:
    int evaluateRelay(double input);

    double y;
    double a;
    double b;
    double epsilon;
    int relayState{0};
};
