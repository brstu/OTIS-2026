#pragma once

#include <gmock/gmock.h>

#include <string>

#include "InputSignal.h"

/**
 * @brief Макет входного воздействия на основе Google Mock.
 *
 * Используется для проверки того, что Simulator обращается к сигналу
 * ровно в нужные моменты времени и не дублирует вызовы.
 */
class MockSignal : public InputSignal {
public:
    MOCK_METHOD(double, value, (int tau), (const, override));
    MOCK_METHOD(std::string, name, (), (const, override));
    MOCK_METHOD(std::string, formula, (), (const, override));
    MOCK_METHOD(double, amplitude, (), (const, override));
};
