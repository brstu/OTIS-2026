#include "plant.hpp"

#include <cmath>
#include <stdexcept>

namespace pidlab {

// ---------- DelayedLinearPlant ----------
DelayedLinearPlant::DelayedLinearPlant(double a, double b, int delay) : a_(a), b_(b), delay_(delay) {
    if (delay < 1) throw std::invalid_argument("Delay k must be >= 1.");
}
double DelayedLinearPlant::step(double u) {
    inputs_.push_back(u);
    const long tau = static_cast<long>(inputs_.size()) - 1;
    const long src = tau - delay_;
    const double delayed = src >= 0 ? inputs_[static_cast<std::size_t>(src)] : 0.0;
    y_ = a_ * y_ + b_ * delayed;
    return y_;
}
void DelayedLinearPlant::reset(double y0) {
    y_ = y0;
    inputs_.clear();
}
double DelayedLinearPlant::output() const { return y_; }
std::string DelayedLinearPlant::name() const { return "linear 1.2"; }

// ---------- LogCosPlant ----------
LogCosPlant::LogCosPlant(double a, double b) : a_(a), b_(b) {}
double LogCosPlant::step(double u) {
    y_ = a_ * y_ * std::cos(y_) + b_ * std::log1p(std::fabs(u));
    return y_;
}
void LogCosPlant::reset(double y0) { y_ = y0; }
double LogCosPlant::output() const { return y_; }
std::string LogCosPlant::name() const { return "nonlinear 2.4"; }

// ---------- CubicOdePlant ----------
CubicOdePlant::CubicOdePlant(double a, double b, double dt) : a_(a), b_(b), dt_(dt) {
    if (dt <= 0.0) throw std::invalid_argument("Time step dt must be > 0.");
}
double CubicOdePlant::step(double u) {
    y_ += dt_ * (a_ * y_ * y_ * y_ + b_ * u);
    return y_;
}
void CubicOdePlant::reset(double y0) { y_ = y0; }
double CubicOdePlant::output() const { return y_; }
std::string CubicOdePlant::name() const { return "differential 3.6"; }

// ---------- Factory ----------
PlantCoefficients defaultCoefficients(PlantType type) {
    switch (type) {
        case PlantType::Linear: return {0.9, 0.1, 2};
        case PlantType::Nonlinear: return {0.03, 7.0, 1};
        case PlantType::Ode: return {-1e-4, 0.5, 1};
    }
    return {};
}

std::unique_ptr<Plant> makePlant(PlantType type, double dt, const PlantOverrides& ov) {
    const PlantCoefficients d = defaultCoefficients(type);
    const double a = ov.a.value_or(d.a);
    const double b = ov.b.value_or(d.b);
    switch (type) {
        case PlantType::Linear:
            return std::make_unique<DelayedLinearPlant>(a, b, ov.delay.value_or(d.delay));
        case PlantType::Nonlinear:
            return std::make_unique<LogCosPlant>(a, b);
        case PlantType::Ode:
            return std::make_unique<CubicOdePlant>(a, b, dt);
    }
    return nullptr;
}

bool parsePlantType(const std::string& text, PlantType& out) {
    if (text == "linear") { out = PlantType::Linear; return true; }
    if (text == "nonlinear") { out = PlantType::Nonlinear; return true; }
    if (text == "ode") { out = PlantType::Ode; return true; }
    return false;
}

}  // namespace pidlab
