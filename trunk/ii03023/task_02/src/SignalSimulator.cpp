#include "SignalSimulator.h"

double DefaultSignalSource::getSignal(InputType type, int step) const {
    return Model::getSignal(type, step);
}

std::vector<double> SignalSimulator::run(Model& model, int steps, InputType type, const SignalSource& source) {
    std::vector<double> results;
    if (steps <= 0) {
        return results;
    }

    model.reset(0.0);
    results.push_back(0.0);

    for (int i = 1; i < steps; ++i) {
        double u = source.getSignal(type, i);
        results.push_back(model.calculateNext(u, i));
    }
    return results;
}