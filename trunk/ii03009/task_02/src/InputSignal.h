#pragma once
#include <cmath>

namespace SignalSource {
    inline double step(int timeIndex) {
        if (timeIndex < 0) {
            return 0.0;
        }
        return 1.0;
    }

    inline double impulse(int timeIndex) {
        return timeIndex == 0 ? 1.0 : 0.0;
    }

    inline double harmonic(int timeIndex, double frequency = 0.1) {
        return std::sin(frequency * static_cast<double>(timeIndex));
    }
}