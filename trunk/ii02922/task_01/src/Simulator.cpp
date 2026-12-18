#include "Simulator.h"

#include <stdexcept>
#include <utility>
#include <vector>

Simulator::Simulator(Model& model, const InputSignal& signal, double dt)
    : model_(model), signal_(signal), dt_(dt) {
    if (dt_ <= 0.0) {
        throw std::invalid_argument("Шаг интегрирования dt должен быть > 0");
    }
}

SimulationTable Simulator::run(int steps) {
    if (steps <= 0) {
        throw std::invalid_argument("Количество шагов должно быть > 0");
    }

    model_.reset();

    std::vector<Sample> data;
    data.reserve(static_cast<std::size_t>(steps) + 1);
    data.push_back(Sample{0, signal_.value(0), 0.0});

    for (int tau = 0; tau < steps; ++tau) {
        const double u = signal_.value(tau);
        const double y = model_.step(u, dt_);
        data.push_back(Sample{tau + 1, signal_.value(tau + 1), y});
    }
    return SimulationTable(std::move(data));
}
