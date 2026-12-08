
#include "Model27.h"

Model27::Model27(double initialValue, double multiplier,
                 double inputGain, double deadZone)
    : y(initialValue),
      a(multiplier),
      b(inputGain),
      epsilon(deadZone)
{
}

int Model27::evaluateRelay(double input)
{
    if (input >= epsilon) {
        relayState = 1;
    }
    else if (input <= -epsilon) {
        relayState = -1;
    }

    return relayState;
}

double Model27::step(double input, int time)
{
    (void)time;

    const int relayOutput = evaluateRelay(input);
    const double previousOutput = y;

    y = a * previousOutput + b * relayOutput;

    return y;
}

double Model27::getY() const
{
    return y;
}
