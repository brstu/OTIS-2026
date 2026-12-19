#include <cmath>
#include "model.h"

LinearStateUpdate::LinearStateUpdate(double state_multiplier, double control_multiplier)
    : state_multiplier_(state_multiplier),
      control_multiplier_(control_multiplier) {}

double LinearStateUpdate::step(double previous_state, double control_input) const {
    return state_multiplier_ * previous_state + control_multiplier_ * control_input;
}

DeadZoneStateUpdate::DeadZoneStateUpdate(
    double state_multiplier,
    double control_multiplier,
    double limit
)
    : state_multiplier_(state_multiplier),
      control_multiplier_(control_multiplier),
      limit_(limit) {}

double DeadZoneStateUpdate::apply_limit(double value, double limit) {
    if (value > limit) {
        return value - limit;
    }

    if (value < -limit) {
        return value + limit;
    }

    return 0.0;
}

double DeadZoneStateUpdate::step(double previous_state, double control_input) const {
    const double corrected_input = apply_limit(control_input, limit_);

    return state_multiplier_ * previous_state + control_multiplier_ * corrected_input;
}

SinusoidalStateUpdate::SinusoidalStateUpdate(
    double control_multiplier,
    double time_delta
)
    : control_multiplier_(control_multiplier),
      time_delta_(time_delta) {}

double SinusoidalStateUpdate::step(double previous_state, double control_input) const {
    const double sinus_component = std::sin(control_input);

    return previous_state + time_delta_ * control_multiplier_ * sinus_component;
}