#include "Simulator.h"

auto Simulator::run(Model& model, SignalSource& source, int steps) -> SimulationResult {
    SimulationResult result;
    if (steps <= 0) {
        return result;
    }
    result.u.reserve(static_cast<std::size_t>(steps));
    result.y.reserve(static_cast<std::size_t>(steps));

    for (int k = 0; k < steps; ++k) {
        const double u = source.value(k);
        result.u.push_back(u);
        result.y.push_back(model.step(u));
    }
    return result;
}
