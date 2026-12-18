#pragma once

#include <vector>

#include "model.hpp"
#include "pid_controller.hpp"

struct SimulationRow {
    int step;
    double setpoint;
    double error;
    double control;
    double output;
};

struct SimulationResult {
    std::vector<SimulationRow> rows;
    bool converged;
};

class Simulation {
public:
    Simulation(Model& model, PidController& controller);

    SimulationResult runFixedSteps(double setpoint, int steps);
    SimulationResult runUntilConverged(double setpoint, double tolerance,
                                       int maximumSteps, int stableSamples = 5);

private:
    SimulationResult run(double setpoint, int maximumSteps, double tolerance,
                         int stableSamples);

    Model& model_;
    PidController& controller_;
};
