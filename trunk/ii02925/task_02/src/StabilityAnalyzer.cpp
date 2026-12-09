#include "StabilityAnalyzer.h"

#include <cmath>
#include <stdexcept>

namespace {

constexpr double kEpsilon = 1e-12;
constexpr double kStabilityLimit = 1.0 - kEpsilon;

bool areRootsInsideUnitCircle(const std::pair<std::complex<double>, std::complex<double>>& roots) {
    return (std::abs(roots.first) < kStabilityLimit) &&
           (std::abs(roots.second) < kStabilityLimit);
}

} // namespace

std::pair<std::complex<double>, std::complex<double>> StabilityAnalyzer::computeRoots(double a1, double a2) {
    if (!std::isfinite(a1) || !std::isfinite(a2)) {
        throw std::invalid_argument("Coefficients a1 and a2 must be finite numbers.");
    }
    double discriminantValue = a1 * a1 + 4.0 * a2;
    std::complex<double> discriminant(discriminantValue, 0.0);
    std::complex<double> sqrtD = std::sqrt(discriminant);
    std::complex<double> z1 = (a1 + sqrtD) / 2.0;
    std::complex<double> z2 = (a1 - sqrtD) / 2.0;
    return {z1, z2};
}

bool StabilityAnalyzer::isStable(double a1, double a2) {
    if (!std::isfinite(a1) || !std::isfinite(a2)) {
        return false;
    }
    return areRootsInsideUnitCircle(computeRoots(a1, a2));
}

bool StabilityAnalyzer::checkAndWarn(double a1, double a2, std::ostream& out) {
    if (!std::isfinite(a1) || !std::isfinite(a2)) {
        out << "[WARNING] Invalid (non-finite) coefficients a1/a2! Stability cannot be guaranteed.\n";
        return false;
    }

    auto roots = computeRoots(a1, a2);
    if (areRootsInsideUnitCircle(roots)) {
        return true;
    }

    double mag1 = std::abs(roots.first);
    double mag2 = std::abs(roots.second);

    if (double maxMag = (mag1 > mag2) ? mag1 : mag2; std::abs(maxMag - 1.0) <= kEpsilon) {
        out << "[WARNING] System is on the STABILITY BOUNDARY (|z| = 1)! ";
    } else {
        out << "[WARNING] System is UNSTABLE (divergent process, |z| > 1)! ";
    }

    out << "Characteristic roots on Z-plane: |z1| = " << mag1
        << ", |z2| = " << mag2 << " (strict stability requires |z| < 1).\n";
    return false;
}