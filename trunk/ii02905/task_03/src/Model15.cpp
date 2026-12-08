
#include "Model15.h"

#include <stdexcept>

Model15::Model15(double initialValue, double coefficient1,
                 double coefficient2, double inputCoefficient,
                 int delay, int steps)
    : y(initialValue),
      a1(coefficient1),
      a2(coefficient2),
      b(inputCoefficient),
      k(delay),
      history(steps + delay + 2, initialValue)
{
    if (delay < 0 || steps < 0) {
        throw std::invalid_argument("Delay and steps must be non-negative");
    }
}

double Model15::calculateNextValue(double input, int time) const
{
    const int delayedIndex = time - k;

    const double delayedValue =
        delayedIndex >= 0
            ? history.at(static_cast<std::size_t>(delayedIndex))
            : history.front();

    return a1 * y + a2 * delayedValue + b * input;
}

double Model15::step(double input, int time)
{
    if (time < 0 ||
        static_cast<std::size_t>(time + 1) >= history.size()) {
        throw std::out_of_range("Model15 time index is out of range");
    }

    y = calculateNextValue(input, time);
    history[static_cast<std::size_t>(time + 1)] = y;

    return y;
}

double Model15::getY() const
{
    return y;
}
