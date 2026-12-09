
#include "Simulation.h"

#include <stdexcept>
#include <cmath>
#include <utility>

Simulation::Simulation(std::unique_ptr<Model> model_,
                       PIDController&& controller_,
                       double dt_)
    : model(std::move(model_)),
      controller(std::move(controller_)),
      dt(dt_)
{
    if (!model)
        throw std::invalid_argument("Model cannot be null");

    if (dt <= 0.0)
        throw std::invalid_argument("Time step must be positive");
}

void Simulation::runFixedSteps(double setpoint, int steps)
{
    if (steps <= 0)
        throw std::invalid_argument("Number of steps must be positive");

    results.clear();
    controller.reset();

    for (int i = 0; i < steps; ++i)
    {
        double currentValue = model->getY();

        double control = controller.calculate(
            setpoint, currentValue, dt
        );

        double output = model->step(control, i);
        double error = setpoint - output;

        results.push_back({
            i,
            i * dt,
            setpoint,
            output,
            error,
            control
        });
    }
}

void Simulation::runUntilError(double setpoint,
                               double epsilon,
                               int maxSteps)
{
    if (epsilon <= 0.0 || maxSteps <= 0)
        throw std::invalid_argument("Invalid simulation parameters");

    results.clear();
    controller.reset();

    for (int i = 0; i < maxSteps; ++i)
    {
        double currentValue = model->getY();

        double control = controller.calculate(
            setpoint, currentValue, dt
        );

        double output = model->step(control, i);
        double error = setpoint - output;

        results.push_back({
            i,
            i * dt,
            setpoint,
            output,
            error,
            control
        });

        if (std::abs(error) <= epsilon)
            break;
    }
}

const std::vector<SimulationResult>& Simulation::getResults() const
{
    return results;
}
