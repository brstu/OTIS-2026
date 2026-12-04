#pragma once

#include <cmath>

enum class SignalType {
    Step,
    Impulse,
    Harmonic
};

inline double inputSignal(SignalType type, int step) {
    switch (type) {
    case SignalType::Step:
        return 1.0;
    case SignalType::Impulse:
        return step == 0 ? 1.0 : 0.0;
    case SignalType::Harmonic:
        return std::sin(0.5 * static_cast<double>(step));
    }
    return 0.0;
}
