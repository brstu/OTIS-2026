
#include "plant_models.h"

#include <cmath>
#include <stdexcept>

namespace {
    class PlantOutputException final : public std::runtime_error {
    public:
        PlantOutputException()
            : std::runtime_error("Plant output became non-finite") {}
    };
}

double ControlledPlant::step(double u, double dt) {
    if (!std::isfinite(u) || !std::isfinite(dt) || dt <= 0.0) {
        throw std::invalid_argument(
            "Invalid control input or time step");
    }

    const double nextY = computeNext(u, dt);

    if (!std::isfinite(nextY)) {
        throw PlantOutputException();
    }

    yPrev2_ = yPrev_;
    yPrev_ = y_;
    y_ = nextY;

    return y_;
}

void ControlledPlant::reset() {
    y_ = 0.0;
    yPrev_ = 0.0;
    yPrev2_ = 0.0;
}

PlantModel1_9::PlantModel1_9(
    double a1, double a2, double a3, double b1) noexcept
    : a1_(a1), a2_(a2), a3_(a3), b1_(b1) {}

double PlantModel1_9::computeNext(double u, double) const {
    return a1_ * output()
        + a2_ * previousOutput()
        + a3_ * previousPreviousOutput()
        + b1_ * u;
}

PlantModel2_6::PlantModel2_6(
    double a1, double a2, double b) noexcept
    : a1_(a1), a2_(a2), b_(b) {}

double PlantModel2_6::computeNext(double u, double) const {
    const double yCubed = output() * output() * output();
    const double uSquared = u * u;

    return a1_ * yCubed
        - a2_ * previousOutput()
        + b_ * uSquared;
}

PlantModel3_9::PlantModel3_9(double b) noexcept
    : b_(b) {}

double PlantModel3_9::computeNext(double u, double dt) const {
    return output() + dt * b_ * std::tanh(u);
}
