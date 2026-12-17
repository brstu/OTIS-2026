#include "Model2_5.h"

#include <cmath>
#include <limits>

#include "StabilityAnalyzer.h"

Model2_5::Model2_5(double a, double b) : a_(a), b_(b) {}

void Model2_5::reset() {
    y_ = 0.0;
}

double Model2_5::friction(double u) {
    if (u == 0.0) {
        return 0.0;
    }
    return std::copysign(1.0, u) * (1.0 - std::exp(-std::fabs(u)));
}

double Model2_5::step(double u, double) {
    y_ = a_ * y_ + b_ * friction(u);
    return y_;
}

std::string Model2_5::name() const {
    return "Model 2.5";
}

std::string Model2_5::equation() const {
    return "y[t+1] = a*y[t] + b*sign(u[t])*(1 - exp(-|u[t]|))";
}

bool Model2_5::isStable() const {
    // Локальная устойчивость по линеаризации в точке u = 0:
    // sign(u)*(1-exp(-|u|)) ~ u, поэтому корень характеристического
    // уравнения снова равен a.
    return StabilityAnalyzer::isStableFirstOrder(a_);
}

double Model2_5::characteristicRoot() const {
    return a_;
}

std::vector<std::complex<double>> Model2_5::characteristicRoots() const {
    return StabilityAnalyzer::firstOrderRoots(a_);
}

double Model2_5::steadyState(double u) const {
    if (!isStable()) {
        return std::numeric_limits<double>::quiet_NaN();
    }
    return b_ * friction(u) / (1.0 - a_);
}

double Model2_5::linearizedGain(double u) const {
    // d/du [sign(u)*(1-exp(-|u|))] = exp(-|u|), в точке 0 доопределяем
    // пределом, равным 1.
    return b_ * std::exp(-std::fabs(u));
}
