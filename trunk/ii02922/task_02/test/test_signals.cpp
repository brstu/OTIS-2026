#include <gtest/gtest.h>

#include <cmath>
#include <memory>
#include <stdexcept>
#include <string>

#include "InputSignal.h"

// --- Ступенчатое воздействие -------------------------------------------------

TEST(StepSignalTest, ReturnsConstantValue) {
    const StepSignal signal(2.5);
    EXPECT_DOUBLE_EQ(signal.value(0), 2.5);
    EXPECT_DOUBLE_EQ(signal.value(1), 2.5);
    EXPECT_DOUBLE_EQ(signal.value(1000), 2.5);
    EXPECT_DOUBLE_EQ(signal.amplitude(), 2.5);
}

TEST(StepSignalTest, NameAndFormula) {
    const StepSignal signal;
    EXPECT_EQ(signal.name(), "step");
    EXPECT_FALSE(signal.formula().empty());
}

// --- Импульсное воздействие --------------------------------------------------

TEST(ImpulseSignalTest, OnlyFirstSampleIsNonZero) {
    const ImpulseSignal signal(3.0);
    EXPECT_DOUBLE_EQ(signal.value(0), 3.0);
    for (int tau = 1; tau <= 10; ++tau) {
        EXPECT_DOUBLE_EQ(signal.value(tau), 0.0) << "tau = " << tau;
    }
}

TEST(ImpulseSignalTest, NameAndFormula) {
    const ImpulseSignal signal(3.0);
    EXPECT_EQ(signal.name(), "impulse");
    EXPECT_FALSE(signal.formula().empty());
    EXPECT_DOUBLE_EQ(signal.amplitude(), 3.0);
}

// --- Гармоническое воздействие -----------------------------------------------

TEST(HarmonicSignalTest, ZeroAtOrigin) {
    const HarmonicSignal signal(1.0, 1.0);
    EXPECT_DOUBLE_EQ(signal.value(0), 0.0);
}

TEST(HarmonicSignalTest, MatchesSineFormula) {
    const double amplitude = 1.5;
    const double omega = 0.7;
    const HarmonicSignal signal(amplitude, omega);
    for (int tau = 0; tau <= 20; ++tau) {
        const double expected =
            amplitude * std::sin(omega * static_cast<double>(tau));
        EXPECT_NEAR(signal.value(tau), expected, 1e-12) << "tau = " << tau;
    }
    EXPECT_DOUBLE_EQ(signal.amplitude(), amplitude);
    EXPECT_DOUBLE_EQ(signal.omega(), omega);
}

TEST(HarmonicSignalTest, IsPeriodic) {
    // omega = pi/2 => период 4 шага.
    const HarmonicSignal signal(1.0, 3.14159265358979323846 / 2.0);
    for (int tau = 0; tau <= 8; ++tau) {
        EXPECT_NEAR(signal.value(tau), signal.value(tau + 4), 1e-12)
            << "tau = " << tau;
    }
}

TEST(HarmonicSignalTest, NameAndFormula) {
    const HarmonicSignal signal;
    EXPECT_EQ(signal.name(), "harmonic");
    EXPECT_FALSE(signal.formula().empty());
}

// --- Разбор имени сигнала ----------------------------------------------------

TEST(ParseSignalTypeTest, RecognizesEnglishNames) {
    EXPECT_EQ(parseSignalType("step"), SignalType::Step);
    EXPECT_EQ(parseSignalType("impulse"), SignalType::Impulse);
    EXPECT_EQ(parseSignalType("harmonic"), SignalType::Harmonic);
}

TEST(ParseSignalTypeTest, RecognizesRussianNames) {
    EXPECT_EQ(parseSignalType("ступенчатое"), SignalType::Step);
    EXPECT_EQ(parseSignalType("импульсное"), SignalType::Impulse);
    EXPECT_EQ(parseSignalType("гармоническое"), SignalType::Harmonic);
}

TEST(ParseSignalTypeTest, RejectsUnknownName) {
    EXPECT_THROW(parseSignalType("ramp"), std::invalid_argument);
    EXPECT_THROW(parseSignalType(""), std::invalid_argument);
}

// --- Фабрика сигналов --------------------------------------------------------

TEST(SignalFactoryTest, CreatesExpectedConcreteTypes) {
    const std::unique_ptr<InputSignal> step =
        makeSignal(SignalType::Step, 2.0);
    const std::unique_ptr<InputSignal> impulse =
        makeSignal(SignalType::Impulse, 3.0);
    const std::unique_ptr<InputSignal> harmonic =
        makeSignal(SignalType::Harmonic, 4.0, 0.5);

    ASSERT_NE(dynamic_cast<StepSignal*>(step.get()), nullptr);
    ASSERT_NE(dynamic_cast<ImpulseSignal*>(impulse.get()), nullptr);
    ASSERT_NE(dynamic_cast<HarmonicSignal*>(harmonic.get()), nullptr);

    EXPECT_DOUBLE_EQ(step->value(5), 2.0);
    EXPECT_DOUBLE_EQ(impulse->value(5), 0.0);
    EXPECT_NEAR(harmonic->value(1), 4.0 * std::sin(0.5), 1e-12);
}

TEST(SignalFactoryTest, UnknownEnumFallsBackToStepSignal) {
    const std::unique_ptr<InputSignal> signal =
        makeSignal(static_cast<SignalType>(99), 2.0);
    ASSERT_NE(dynamic_cast<StepSignal*>(signal.get()), nullptr);
    EXPECT_DOUBLE_EQ(signal->value(3), 2.0);
}
