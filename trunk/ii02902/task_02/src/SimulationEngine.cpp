#include "SimulationEngine.h"

#include <cmath>
#include <stdexcept>
#include <utility>

DynamicSystem::DynamicSystem(std::string titleValue) noexcept
    : systemTitle(std::move(titleValue)) {}

DynamicSystem::~DynamicSystem() = default;

const std::string& DynamicSystem::title() const noexcept {
    return systemTitle;
}

ConstantDrive::ConstantDrive(double amplitude) : level(amplitude) {
    if (!std::isfinite(level)) {
        throw std::invalid_argument("Step signal amplitude must be finite.");
    }
}

double ConstantDrive::sampleAt(std::size_t /*tick*/) const {
    return level;
}

UnitImpulseDrive::UnitImpulseDrive(double amplitude) : peak(amplitude) {
    if (!std::isfinite(peak)) {
        throw std::invalid_argument("Impulse amplitude must be finite.");
    }
}

double UnitImpulseDrive::sampleAt(std::size_t tick) const {
    return (tick == 0) ? peak : 0.0;
}

SineWaveDrive::SineWaveDrive(double amp, double freq)
    : amplitude(amp), omega(freq) {
    if (!std::isfinite(amplitude) || !std::isfinite(omega)) {
        throw std::invalid_argument("Harmonic signal parameters must be finite.");
    }
}

double SineWaveDrive::sampleAt(std::size_t tick) const {
    return amplitude * std::sin(omega * static_cast<double>(tick));
}

std::vector<StepRecord> SimulationRunner::execute(
    DynamicSystem& system,
    const ControlSignal& signal,
    std::size_t totalSteps
) {
    if (totalSteps == 0) {
        throw std::invalid_argument("Simulation step count must be positive.");
    }

    std::vector<StepRecord> trace;
    trace.reserve(totalSteps);

    for (std::size_t tick = 0; tick < totalSteps; ++tick) {
        const double control = signal.sampleAt(tick);
        const double state = system.nextValue(control);
        trace.push_back(StepRecord{tick, control, state});
    }
    return trace;
}