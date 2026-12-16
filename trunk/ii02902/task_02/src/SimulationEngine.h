#ifndef OTIS_II02902_TASK02_SIMULATION_ENGINE_H
#define OTIS_II02902_TASK02_SIMULATION_ENGINE_H

#include <cstddef>
#include <vector>

#include "ControlSignal.h"
#include "DynamicSystem.h"

struct StepRecord {
    std::size_t tick;
    double input;
    double output;
};

class ConstantDrive final : public ControlSignal {
private:
    double level;

public:
    explicit ConstantDrive(double amplitude);
    [[nodiscard]] double sampleAt(std::size_t tick) const override;
};

class UnitImpulseDrive final : public ControlSignal {
private:
    double peak;

public:
    explicit UnitImpulseDrive(double amplitude = 1.0);
    [[nodiscard]] double sampleAt(std::size_t tick) const override;
};

class SineWaveDrive final : public ControlSignal {
private:
    double amplitude;
    double omega;

public:
    explicit SineWaveDrive(double amp = 1.0, double freq = 1.0);
    [[nodiscard]] double sampleAt(std::size_t tick) const override;
};

class SimulationRunner {
public:
    [[nodiscard]] static std::vector<StepRecord> execute(
        DynamicSystem& system,
        const ControlSignal& signal,
        std::size_t totalSteps
    );
};

#endif // OTIS_II02902_TASK02_SIMULATION_ENGINE_H