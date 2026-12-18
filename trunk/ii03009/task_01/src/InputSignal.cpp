#include "InputSignal.h"
#include <cmath>

namespace SignalGenerator {

double evaluate(SignalKind kind, int stepIndex, double gain) {
    if (kind == SignalKind::StepSignal) {
        return gain;
    }
    if (kind == SignalKind::ImpulseSignal) {
        return stepIndex == 0 ? gain : 0.0;
    }
    if (kind == SignalKind::HarmonicSignal) {
        return gain * std::sin(static_cast<double>(stepIndex));
    }
    return 0.0;
}

}