#include <gtest/gtest.h>

#include <cmath>
#include "InputSignal.h"

TEST(InputSignal, StepSignalIsConstantOne) {
    EXPECT_DOUBLE_EQ(SignalGenerator::sample(DiscreteSignalPattern::HeavisideStep, 0), 1.0);
    EXPECT_DOUBLE_EQ(SignalGenerator::sample(DiscreteSignalPattern::HeavisideStep, 17), 1.0);
}

TEST(InputSignal, ImpulseIsOneOnlyAtOrigin) {
    EXPECT_DOUBLE_EQ(SignalGenerator::sample(DiscreteSignalPattern::DiracImpulse, 0), 1.0);
    EXPECT_DOUBLE_EQ(SignalGenerator::sample(DiscreteSignalPattern::DiracImpulse, 1), 0.0);
    EXPECT_DOUBLE_EQ(SignalGenerator::sample(DiscreteSignalPattern::DiracImpulse, 10), 0.0);
}

TEST(InputSignal, HarmonicSignalMatchesSine) {
    EXPECT_DOUBLE_EQ(SignalGenerator::sample(DiscreteSignalPattern::SinusoidalWave, 0), 0.0);
    EXPECT_NEAR(SignalGenerator::sample(DiscreteSignalPattern::SinusoidalWave, 2),
                std::sin(0.8), 1e-12);
}

TEST(InputSignal, NamesAreStable) {
    EXPECT_EQ(SignalGenerator::nameOf(DiscreteSignalPattern::HeavisideStep), "Step");
    EXPECT_EQ(SignalGenerator::nameOf(DiscreteSignalPattern::DiracImpulse), "Impulse");
    EXPECT_EQ(SignalGenerator::nameOf(DiscreteSignalPattern::SinusoidalWave), "Harmonic");
}


TEST(InputSignal, UnknownPatternUsesSafeDefaults) {
    const auto unknown = static_cast<DiscreteSignalPattern>(999);
    EXPECT_DOUBLE_EQ(SignalGenerator::sample(unknown, 5), 0.0);
    EXPECT_EQ(SignalGenerator::nameOf(unknown), "Step");
}
