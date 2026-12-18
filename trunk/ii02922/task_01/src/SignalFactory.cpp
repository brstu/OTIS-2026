#include "SignalFactory.h"

#include <stdexcept>

SignalType SignalFactory::parse(std::string_view text) {
    if (text == "step" || text == "ступенчатое") {
        return SignalType::Step;
    }
    if (text == "impulse" || text == "импульсное") {
        return SignalType::Impulse;
    }
    if (text == "harmonic" || text == "гармоническое") {
        return SignalType::Harmonic;
    }
    throw std::invalid_argument(
        "Неизвестный тип сигнала (ожидается step, impulse или harmonic)");
}

std::unique_ptr<InputSignal> SignalFactory::create(SignalType type,
                                                   double amplitude,
                                                   double omega) {
    switch (type) {
        case SignalType::Step:
            return std::make_unique<StepSignal>(amplitude);
        case SignalType::Impulse:
            return std::make_unique<ImpulseSignal>(amplitude);
        case SignalType::Harmonic:
            return std::make_unique<HarmonicSignal>(amplitude, omega);
        default:
            break;
    }
    return std::make_unique<StepSignal>(amplitude);
}
