#pragma once
#include <string>

#include "InputSignal.h"

// Абстрактный источник входного воздействия u(k).
// Нужен, чтобы в тестах подменять сигнал mock-объектом (Google Mock).
class SignalSource {
public:
    virtual ~SignalSource() = default;
    virtual auto value(int step_k) -> double = 0;
    virtual auto name() const -> std::string = 0;
};

// Реальный источник: оборачивает статический InputSignal из ЛР1
// (ступенчатый / импульсный / гармонический режим).
class BuiltinSignalSource : public SignalSource {
public:
    explicit BuiltinSignalSource(SignalType mode) : mode_(mode) {}

    auto value(int step_k) -> double override {
        return InputSignal::getSignal(mode_, step_k);
    }
    auto name() const -> std::string override {
        return InputSignal::getSignalName(mode_);
    }

private:
    SignalType mode_;
};
