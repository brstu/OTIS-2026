#pragma once
#include <vector>

#include "Model.h"
#include "SignalSource.h"

struct SimulationResult {
    std::vector<double> u; // входное воздействие на каждом шаге
    std::vector<double> y; // выход модели на каждом шаге
};

// Прогоняет модель на заданном числе шагов под управлением источника сигнала.
class Simulator {
public:
    static auto run(Model& model, SignalSource& source, int steps) -> SimulationResult;
};
