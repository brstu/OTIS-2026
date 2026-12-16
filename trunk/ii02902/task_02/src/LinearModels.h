#ifndef OTIS_II02902_TASK02_LINEAR_MODELS_H
#define OTIS_II02902_TASK02_LINEAR_MODELS_H

#include <cstddef>
#include <deque>

#include "DynamicSystem.h"

class DelayedLinearModel final : public DynamicSystem {
private:
    double coeffA;
    double coeffB;
    std::size_t delaySteps;
    double initialState;
    double currentState;
    std::deque<double> inputHistory;

public:
    DelayedLinearModel(double aVal, double bVal, std::size_t delayK, double y0 = 0.0);

    [[nodiscard]] double nextValue(double input) override;
    void restoreInitial() override;
};

#endif // OTIS_II02902_TASK02_LINEAR_MODELS_H