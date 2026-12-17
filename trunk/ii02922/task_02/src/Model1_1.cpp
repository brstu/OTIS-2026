#include "Model1_1.h"

#include <cmath>
#include <limits>
#include <stdexcept>

#include "StabilityAnalyzer.h"

Model1_1::Model1_1(double a, double b) : a_(a), b_(b) {}

void Model1_1::reset() {
    y_ = 0.0;
}

double Model1_1::step(double u, double) {
    y_ = a_ * y_ + b_ * u;
    return y_;
}

std::string Model1_1::name() const {
    return "Model 1.1";
}

std::string Model1_1::equation() const {
    return "y[t+1] = a*y[t] + b*u[t]";
}

bool Model1_1::isStable() const {
    return StabilityAnalyzer::isStableFirstOrder(a_);
}

double Model1_1::characteristicRoot() const {
    return a_;
}

std::vector<std::complex<double>> Model1_1::characteristicRoots() const {
    return StabilityAnalyzer::firstOrderRoots(a_);
}

double Model1_1::steadyState(double u) const {
    // Равновесие существует только у устойчивой рекуррентной модели;
    // при |a| >= 1 (включая a = 1) конечного установившегося значения нет.
    if (!isStable()) {
        return std::numeric_limits<double>::quiet_NaN();
    }
    return b_ * u / (1.0 - a_);
}

double Model1_1::analyticStepResponse(int n, double u0) const {
    if (n < 0) {
        throw std::invalid_argument("Номер шага n должен быть >= 0");
    }
    if (std::fabs(a_ - 1.0) < 1e-15) {
        return b_ * u0 * static_cast<double>(n);
    }
    return b_ * u0 * (1.0 - std::pow(a_, static_cast<double>(n))) /
           (1.0 - a_);
}
