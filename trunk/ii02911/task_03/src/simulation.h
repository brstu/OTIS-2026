#pragma once

#include "pid_controller.h"
#include "plant_models.h"

#include <string>
#include <vector>

enum class SimulationMode {
    FixedSteps = 1,
    TargetError = 2
};

struct SimulationParams {
    SimulationMode mode{SimulationMode::FixedSteps};
    double setpoint{10.0};
    double dt{0.1};
    int steps{100};
    double epsilon{0.05};
    int maxSteps{5000};
    int settleStreak{5};
};

struct SimulationSample {
    int step{0};
    double setpoint{0.0};
    double control{0.0};
    double output{0.0};
    double error{0.0};
};

std::vector<SimulationSample> runSimulation(
    ControlledPlant& plant,
    DiscretePidController& pid,
    const SimulationParams& params);

void writeResultsCsv(const std::string& filePath, const std::vector<SimulationSample>& samples);
