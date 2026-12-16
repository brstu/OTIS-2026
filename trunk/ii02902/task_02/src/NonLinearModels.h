#ifndef OTIS_II02902_TASK02_NONLINEAR_MODELS_H
#define OTIS_II02902_TASK02_NONLINEAR_MODELS_H

#include "DynamicSystem.h"

class LogCosineModel final : public DynamicSystem {
private:
    double coeffA;
    double coeffB;
    double initialState;
    double currentState;

public:
    LogCosineModel(double aVal, double bVal, double y0 = 0.0);

    [[nodiscard]] double nextValue(double input) override;
    void restoreInitial() override;
};

#endif // OTIS_II02902_TASK02_NONLINEAR_MODELS_H