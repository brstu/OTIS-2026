// Input.cpp
#include "Input.h"
#include <cmath>

namespace task02_input {

double sample_at(const SignalConfig& cfg, double time_s) {
    switch (cfg.kind) {
        case SignalKind::Step:
            return (time_s >= 0.0) ? cfg.amplitude : 0.0;
        case SignalKind::Impulse:
            return (std::fabs(time_s) < 1e-9) ? cfg.amplitude : 0.0;
        case SignalKind::Harmonic:
            return cfg.amplitude * std::sin(cfg.frequency * time_s + cfg.phase);
    }
    return 0.0;
}

void fill_samples(const SignalConfig& cfg, double dt, double* out, std::size_t count) {
    if (!out || count == 0 || dt <= 0.0) {
        return;
    }
    for (std::size_t i = 0; i < count; ++i) {
        out[i] = sample_at(cfg, dt * static_cast<double>(i));
    }
}

} // namespace task02_input
