#include "StabilityAnalyzer.h"

#include <cmath>
#include <stdexcept>

StabilityReport StabilityAnalyzer::evaluate(double coeffA, std::size_t delaySteps) {
    if (!std::isfinite(coeffA)) {
        throw std::invalid_argument("Coefficient a must be a finite number.");
    }
    if (delaySteps == 0) {
        throw std::invalid_argument("Delay step k must be at least 1.");
    }

    const double modulus = std::abs(coeffA);
    const bool boundary = std::abs(modulus - 1.0) <= kTolerance;
    const bool stable = modulus < (1.0 - kTolerance);

    return StabilityReport{coeffA, delaySteps, stable, boundary};
}

bool StabilityAnalyzer::isStable(double coeffA) {
    if (!std::isfinite(coeffA)) {
        return false;
    }
    return std::abs(coeffA) < (1.0 - kTolerance);
}

bool StabilityAnalyzer::verifyAndWarn(double coeffA, std::size_t delaySteps, std::ostream& output) {
    if (!std::isfinite(coeffA) || delaySteps == 0) {
        output << "[WARNING] Invalid parameters for stability check (a must be finite, k >= 1).\n";
        return false;
    }

    const StabilityReport report = evaluate(coeffA, delaySteps);
    if (report.isAsymptoticallyStable) {
        return true;
    }

    const double poleModulus = std::abs(report.dominantPole);
    if (report.isOnBoundary) {
        output << "[WARNING] Model 1.2 lies on the Z-plane stability boundary (|z| = 1). ";
    } else {
        output << "[WARNING] Model 1.2 is UNSTABLE and produces a divergent process (|z| > 1). ";
    }

    output << "Dominant pole z1 = " << report.dominantPole
           << " (|z1| = " << poleModulus
           << "), origin pole z = 0 (multiplicity k = " << report.delayMultiplicity
           << "). Asymptotic stability requires |a| < 1.\n";
    return false;
}