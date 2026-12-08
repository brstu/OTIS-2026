
#pragma once

#include "Model.h"

class Model39 : public Model
{
public:
    Model39(double initialValue, double gain, double timeStep);

    double step(double input, int time) override;
    double getY() const override;

private:
    double calculateIncrement(double input) const;

    double y;
    double b;
    double dt;
};
