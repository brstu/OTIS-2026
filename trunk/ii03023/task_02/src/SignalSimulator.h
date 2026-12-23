#ifndef SIGNAL_SIMULATOR_H
#define SIGNAL_SIMULATOR_H

#include "Model.h"
#include <vector>

class SignalSource {
public:
    virtual ~SignalSource() = default;
    virtual double getSignal(InputType type, int step) const = 0;
};

class DefaultSignalSource : public SignalSource {
public:
    double getSignal(InputType type, int step) const override;
};

class SignalSimulator {
public:
    static std::vector<double> run(Model& model, int steps, InputType type, const SignalSource& source);
};

#endif // SIGNAL_SIMULATOR_H