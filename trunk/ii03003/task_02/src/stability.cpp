#include "stability.hpp"

#include <cmath>
#include <stdexcept>

LinearStability analyzeLinearStability(double a) {
    if (!std::isfinite(a)) {
        throw std::invalid_argument("Coefficient a must be finite");
    }

    return {a, std::abs(a) < 1.0};
}

