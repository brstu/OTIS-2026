#include "Simulation.h"

#include <cmath>
#include <stdexcept>
#include <utility>

Model::Model(std::string name) noexcept : label(std::move(name)) {}

Model::~Model() = default;

const std::string& Model::getName() const noexcept {
    return label;
}

StepSignal::StepSignal(double amp) : amplitude(amp) {
    if (!std::isfinite(amplitude)) {
        throw std::invalid_argument("StepSignal amplitude must be finite.");
    }
}

double StepSignal::getSignal(int /*stepIndex*/) const {
    return amplitude;
}

ImpulseSignal::ImpulseSignal(double amp) : amplitude(amp) {
    if (!std::isfinite(amplitude)) {
        throw std::invalid_argument("ImpulseSignal amplitude must be finite.");
    }
}

double ImpulseSignal::getSignal(int stepIndex) const {
    return (stepIndex == 0) ? amplitude : 0.0;
}

HarmonicSignal::HarmonicSignal(double amp, double freq)
    : amplitude(amp), frequency(freq) {
    if (!std::isfinite(amplitude) || !std::isfinite(frequency)) {
        throw std::invalid_argument("HarmonicSignal parameters must be finite.");
    }
}

double HarmonicSignal::getSignal(int stepIndex) const {
    return amplitude * std::sin(frequency * static_cast<double>(stepIndex));
}

std::vector<SimulationPoint> runSimulation(Model& model, const ISignalSource& signal, int steps) {
    if (steps <= 0) {
        throw std::invalid_argument("Number of simulation steps must be greater than 0.");
    }

    model.reset();
    std::vector<SimulationPoint> results;
    results.reserve(static_cast<std::size_t>(steps));

    for (int t = 0; t < steps; ++t) {
        double uVal = signal.getSignal(t);
        double yVal = model.step(uVal);
        results.push_back({t, uVal, yVal});
    }

    return results;
}