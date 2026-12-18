#pragma once

#include <gmock/gmock.h>

#include <string>

#include "InputSignal.h"
#include "Model.h"

/// Макет входного сигнала для проверки взаимодействий с Simulator.
class MockSignal : public InputSignal {
public:
    MOCK_METHOD(double, value, (int tau), (const, override));
    MOCK_METHOD(std::string, name, (), (const, override));
    MOCK_METHOD(std::string, formula, (), (const, override));
};

/// Макет модели для проверки порядка вызовов reset() и step().
class MockModel : public Model {
public:
    MOCK_METHOD(void, reset, (), (override));
    MOCK_METHOD(double, step, (double u, double dt), (override));
    MOCK_METHOD(std::string, name, (), (const, override));
    MOCK_METHOD(std::string, equation, (), (const, override));
    MOCK_METHOD(bool, isStable, (), (const, override));
    MOCK_METHOD(double, characteristicRoot, (), (const, override));
};
