#ifndef OTIS_II02902_TASK02_DIFF_EQUATIONS_H
#define OTIS_II02902_TASK02_DIFF_EQUATIONS_H

#include "DynamicSystem.h"

// Model 3.6: dy/dt = a * y^3 + b * u  (Euler integration with step dt)
class CubicEulerModel final : public DynamicSystem {
private:
    double coeffA;
    double coeffB;
    double timeStep;
    double initialState;
    double currentState;

public:
    CubicEulerModel(double aVal, double bVal, double dtVal, double y0 = 0.0);

    [[nodiscard]] double nextValue(double input) override;
    void restoreInitial() override;
};

#endif // OTIS_II02902_TASK02_DIFF_EQUATIONS_H