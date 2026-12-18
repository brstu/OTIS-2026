#include "models.hpp"

DelayedLinearModel::DelayedLinearModel(double a, double b, std::size_t delay)
    : a_(a), b_(b), delay_(delay) {}

std::string DelayedLinearModel::id() const {
    return "model_1_2";
}

std::string DelayedLinearModel::title() const {
    return "Model 1.2 (linear input delay)";
}

double DelayedLinearModel::nextStep(const SimulationState& state) const {
    const double delayedInput = state.step >= delay_
        ? state.inputs[state.step - delay_]
        : 0.0;
    return a_ * state.y + b_ * delayedInput;
}

PolynomialNonlinearModel::PolynomialNonlinearModel(double a1, double a2, double b)
    : a1_(a1), a2_(a2), b_(b) {}

std::string PolynomialNonlinearModel::id() const {
    return "model_2_6";
}

std::string PolynomialNonlinearModel::title() const {
    return "Model 2.6 (nonlinear polynomial)";
}

double PolynomialNonlinearModel::nextStep(const SimulationState& state) const {
    return a1_ * state.y * state.y * state.y
        - a2_ * state.yPrevious
        + b_ * state.u * state.u;
}

OffsetEulerModel::OffsetEulerModel(double a, double b)
    : a_(a), b_(b) {}

std::string OffsetEulerModel::id() const {
    return "model_3_10";
}

std::string OffsetEulerModel::title() const {
    return "Model 3.10 (Euler method)";
}

double OffsetEulerModel::nextStep(const SimulationState& state) const {
    return state.y + state.dt * (-a_ * state.y + b_ + state.u);
}
