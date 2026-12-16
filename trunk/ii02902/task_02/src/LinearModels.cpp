#include "LinearModels.h"

#include <cmath>
#include <stdexcept>

DelayedLinearModel::DelayedLinearModel(double aVal, double bVal, std::size_t delayK, double y0)
    : DynamicSystem("Model 1.2"),
      coeffA(aVal),
      coeffB(bVal),
      delaySteps(delayK),
      initialState(y0),
      currentState(y0),
      inputHistory(delayK, 0.0) {
    if (!std::isfinite(coeffA) || !std::isfinite(coeffB) || !std::isfinite(initialState)) {
        throw std::invalid_argument("Model 1.2 coefficients and y0 must be finite.");
    }
    if (delaySteps == 0) {
        throw std::invalid_argument("Model 1.2 delay step k must be >= 1.");
    }
}

double DelayedLinearModel::nextValue(double input) {
    if (!std::isfinite(input)) {
        throw std::invalid_argument("Model 1.2 input u must be finite.");
    }
    const double delayedInput = inputHistory.front();
    inputHistory.pop_front();
    inputHistory.push_back(input);

    currentState = coeffA * currentState + coeffB * delayedInput;
    return currentState;
}

void DelayedLinearModel::restoreInitial() {
    currentState = initialState;
    inputHistory.assign(delaySteps, 0.0);
}