#include "stability_analyzer.h"

#include <cmath>

namespace {
constexpr double kEpsilon = 1e-10;
}

bool StabilityAnalyzer::isStable(double a1, double a2, double a3) {
    const double b1 = -a1;
    const double b2 = -a2;
    const double b3 = -a3;

    const bool constantCondition = std::abs(b3) < 1.0 - kEpsilon;
    const bool positiveRootCondition = 1.0 + b1 + b2 + b3 > kEpsilon;
    const bool negativeRootCondition = 1.0 - b1 + b2 - b3 > kEpsilon;
    const bool thirdCondition =
        1.0 - b2 + b1 * b3 - b3 * b3 > kEpsilon;
    return constantCondition
        && positiveRootCondition
        && negativeRootCondition
        && thirdCondition;
}
