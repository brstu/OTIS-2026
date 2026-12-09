#pragma once

#include "ISignalSource.h"
#include "Model.h"

#include <vector>

struct SimulationPoint {
    int step;
    double u;
    double y;
};

class StepSignal final : public ISignalSource {
private:
    double amplitude;

public:
    explicit StepSignal(double amp = 1.0);
    double getSignal(int stepIndex) const override;
};

class ImpulseSignal final : public ISignalSource {
private:
    double amplitude;

public:
    explicit ImpulseSignal(double amp = 1.0);
    double getSignal(int stepIndex) const override;
};

class HarmonicSignal final : public ISignalSource {
private:
    double amplitude;
    double frequency;

public:
    explicit HarmonicSignal(double amp = 1.0, double freq = 1.0);
    double getSignal(int stepIndex) const override;
};

std::vector<SimulationPoint> runSimulation(Model& model, const ISignalSource& signal, int steps);