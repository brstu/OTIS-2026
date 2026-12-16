#include "NonLinearModels.h"

#include <cmath>
#include <stdexcept>

LogCosineModel::LogCosineModel(double aVal, double bVal, double y0)
    : DynamicSystem("Model 2.4"),
      coeffA(aVal),
      coeffB(bVal),
      initialState(y0),
      currentState(y0) {
    if (!std::isfinite(coeffA) || !std::isfinite(coeffB) || !std::isfinite(initialState)) {
        throw std::invalid_argument("Model 2.4 coefficients and y0 must be finite.");
    }
}

double LogCosineModel::nextValue(double input) {
    if (!std::isfinite(input)) {
        throw std::invalid_argument("Model 2.4 input u must be finite.");
    }
    const double feedbackTerm = coeffA * currentState * std::cos(currentState);
    const double controlTerm = coeffB * std::log1p(std::abs(input));
    currentState = feedbackTerm + controlTerm;
    return currentState;
}

void LogCosineModel::restoreInitial() {
    currentState = initialState;
}