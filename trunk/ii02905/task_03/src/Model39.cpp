
#include "Model39.h"

#include <cmath>

Model39::Model39(double initialValue, double gain, double timeStep)
    : y(initialValue),
      b(gain),
      dt(timeStep)
{
}

double Model39::calculateIncrement(double input) const
{
    const double limitedInput = std::tanh(input);
    return dt * b * limitedInput;
}

double Model39::step(double input, int time)
{
    (void)time;

    const double increment = calculateIncrement(input);
    y += increment;

    return y;
}

double Model39::getY() const
{
    return y;
}
