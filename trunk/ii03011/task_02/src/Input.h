// Input.h
#ifndef II03011_TASK02_INPUT_H
#define II03011_TASK02_INPUT_H

#include <cstddef>

namespace task02_input {

enum class SignalKind {
    Step,
    Impulse,
    Harmonic
};

struct SignalConfig {
    SignalKind kind;
    double amplitude;
    double frequency;
    double phase;
};

double sample_at(const SignalConfig& cfg, double time_s);
void fill_samples(const SignalConfig& cfg, double dt, double* out, std::size_t count);

} // namespace task02_input

#endif
