#pragma once
#include <cmath>
#include <iostream>

namespace StabilityCheck {
    inline bool isSecondOrderStable(double alpha1, double alpha2) {
        const bool firstBound = (1.0 - alpha1 - alpha2) > 0.0;
        const bool secondBound = (1.0 + alpha1 - alpha2) > 0.0;
        const bool thirdBound = std::abs(alpha2) < 1.0;
        return firstBound && secondBound && thirdBound;
    }

    inline void warnIfUnstable(double alpha1, double alpha2) {
        if (isSecondOrderStable(alpha1, alpha2)) {
            return;
        }
        std::cout << "[WARN] Unstable linear model parameters: a1="
                  << alpha1 << ", a2=" << alpha2 << '\n';
    }
}