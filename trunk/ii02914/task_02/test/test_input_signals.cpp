// Тесты генератора входных воздействий: ступенчатое, импульсное, гармоническое.
#include <gtest/gtest.h>

#include <cmath>
#include <string>

#include "InputSignal.h"
#include "SignalSource.h"

// ---------------------------------------------------------- таблица (режим, k) -> u
struct SignalCase {
    std::string label;
    SignalType mode;
    int k;
    double expected;
};

class InputSignalTable : public ::testing::TestWithParam<SignalCase> {};

TEST_P(InputSignalTable, ReturnsExpectedValue) {
    const SignalCase& c = GetParam();
    EXPECT_NEAR(InputSignal::getSignal(c.mode, c.k), c.expected, 1e-12) << c.label;
}

INSTANTIATE_TEST_SUITE_P(
    Modes, InputSignalTable,
    ::testing::Values(
        SignalCase{"step_k0", SignalType::STEP, 0, 1.0},
        SignalCase{"step_k1", SignalType::STEP, 1, 1.0},
        SignalCase{"step_k100", SignalType::STEP, 100, 1.0},
        SignalCase{"impulse_k0", SignalType::IMPULSE, 0, 1.0},
        SignalCase{"impulse_k1", SignalType::IMPULSE, 1, 0.0},
        SignalCase{"impulse_k50", SignalType::IMPULSE, 50, 0.0},
        SignalCase{"harmonic_k0", SignalType::HARMONIC, 0, 0.0},
        SignalCase{"harmonic_k1", SignalType::HARMONIC, 1, std::sin(0.4)},
        SignalCase{"harmonic_k5", SignalType::HARMONIC, 5, std::sin(2.0)},
        SignalCase{"harmonic_k10", SignalType::HARMONIC, 10, std::sin(4.0)}),
    [](const ::testing::TestParamInfo<SignalCase>& info) { return info.param.label; });

// ---------------------------------------------------------------- свойства
TEST(InputSignalTest, HarmonicIsBoundedByOne) {
    for (int k = 0; k < 500; ++k) {
        EXPECT_LE(std::abs(InputSignal::getSignal(SignalType::HARMONIC, k)), 1.0);
    }
}

TEST(InputSignalTest, ImpulseHasUnitEnergy) {
    double energy = 0.0;
    for (int k = 0; k < 100; ++k) {
        const double u = InputSignal::getSignal(SignalType::IMPULSE, k);
        energy += u * u;
    }
    EXPECT_DOUBLE_EQ(energy, 1.0);
}

TEST(InputSignalTest, NamesOfModes) {
    EXPECT_EQ(InputSignal::getSignalName(SignalType::STEP), "Step");
    EXPECT_EQ(InputSignal::getSignalName(SignalType::IMPULSE), "Impulse");
    EXPECT_EQ(InputSignal::getSignalName(SignalType::HARMONIC), "Harmonic");
}

TEST(InputSignalTest, UnknownModeFallsBackToSafeDefaults) {
    const auto bogus = static_cast<SignalType>(999);
    EXPECT_DOUBLE_EQ(InputSignal::getSignal(bogus, 3), 0.0);
    EXPECT_EQ(InputSignal::getSignalName(bogus), "Unknown");
}

// ------------------------------------------------------ BuiltinSignalSource
TEST(BuiltinSignalSourceTest, DelegatesToInputSignal) {
    BuiltinSignalSource impulse(SignalType::IMPULSE);
    EXPECT_DOUBLE_EQ(impulse.value(0), 1.0);
    EXPECT_DOUBLE_EQ(impulse.value(1), 0.0);
    EXPECT_EQ(impulse.name(), "Impulse");

    BuiltinSignalSource harmonic(SignalType::HARMONIC);
    EXPECT_NEAR(harmonic.value(2), std::sin(0.8), 1e-12);
    EXPECT_EQ(harmonic.name(), "Harmonic");
}
