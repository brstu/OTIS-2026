#include "DiffEquations.h"

#include <cmath>
#include <stdexcept>

CubicEulerModel::CubicEulerModel(double aVal, double bVal, double dtVal, double y0)
    : DynamicSystem("Model 3.6"),
      coeffA(aVal),
      coeffB(bVal),
      timeStep(dtVal),
      initialState(y0),
      currentState(y0) {
    if (!std::isfinite(coeffA) || !std::isfinite(coeffB) ||
        !std::isfinite(timeStep) || !std::isfinite(initialState)) {
        throw std::invalid_argument("Model 3.6 parameters must be finite.");
    }
    if (timeStep <= 0.0) {
        throw std::invalid_argument("Model 3.6 time step dt must be strictly positive.");
    }
}

double CubicEulerModel::nextValue(double input) {
    if (!std::isfinite(input)) {
        throw std::invalid_argument("Model 3.6 input u must be finite.");
    }
    const double derivative = coeffA * currentState * currentState * currentState + coeffB * input;
    currentState += timeStep * derivative;
    return currentState;
}

void CubicEulerModel::restoreInitial() {
    currentState = initialState;
}