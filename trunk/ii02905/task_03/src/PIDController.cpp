
#include "PIDController.h"

#include <algorithm>
#include <stdexcept>

PIDController::PIDController(double kp_, double ki_, double kd_,
                             double outputMin_, double outputMax_)
    : kp(kp_),
      ki(ki_),
      kd(kd_),
      integral(0.0),
      previousError(0.0),
      outputMin(outputMin_),
      outputMax(outputMax_)
{
    if (outputMin >= outputMax_)
        throw std::invalid_argument("Invalid output limits");
}

double PIDController::calculate(double setpoint,
                                double currentValue,
                                double dt)
{
    if (dt <= 0.0)
        throw std::invalid_argument("Time step must be positive");

    double error = setpoint - currentValue;

    integral += error * dt;

    double derivative = (error - previousError) / dt;

    double output = kp * error
                  + ki * integral
                  + kd * derivative;

    previousError = error;

    return std::clamp(output, outputMin, outputMax);
}

void PIDController::reset()
{
    integral = 0.0;
    previousError = 0.0;
}

double PIDController::getIntegral() const
{
    return integral;
}
