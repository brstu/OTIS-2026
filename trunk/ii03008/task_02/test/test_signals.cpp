#include <cmath>
#include <utility>

#include <gtest/gtest.h>

#include "input_signal.h"

class SignalTest : public testing::TestWithParam<std::pair<SignalType, double>> {};

TEST_P(SignalTest, ProducesExpectedControlMode) {
    const auto [signal, expected] = GetParam();
    EXPECT_DOUBLE_EQ(inputSignal(signal, 0), expected);
}

INSTANTIATE_TEST_SUITE_P(
    ControlModes,
    SignalTest,
    testing::Values(
        std::make_pair(SignalType::Step, 1.0),
        std::make_pair(SignalType::Impulse, 1.0),
        std::make_pair(SignalType::Harmonic, 0.0)));

TEST(InputSignalTest, HarmonicSignalChangesWithStep) {
    EXPECT_NE(inputSignal(SignalType::Harmonic, 1), inputSignal(SignalType::Harmonic, 2));
}
