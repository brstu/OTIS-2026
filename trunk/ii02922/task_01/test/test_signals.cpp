#include <gtest/gtest.h>

#include <cmath>
#include <memory>
#include <stdexcept>
#include <string>

#include "InputSignal.h"
#include "SignalFactory.h"

namespace {

constexpr double kPi = 3.14159265358979323846;

}  // namespace

// ======================= Конкретные сигналы ================================

TEST(StepSignalTest, ReturnsConstantAmplitude) {
    const StepSignal signal(2.5);
    EXPECT_DOUBLE_EQ(signal.value(0), 2.5);
    EXPECT_DOUBLE_EQ(signal.value(1), 2.5);
    EXPECT_DOUBLE_EQ(signal.value(1000), 2.5);
}

TEST(StepSignalTest, DefaultAmplitudeIsOne) {
    const StepSignal signal;
    EXPECT_DOUBLE_EQ(signal.value(42), 1.0);
}

TEST(StepSignalTest, NameAndFormulaAreFilled) {
    const StepSignal signal;
    EXPECT_EQ(signal.name(), "step");
    EXPECT_FALSE(signal.formula().empty());
}

TEST(ImpulseSignalTest, NonZeroOnlyAtZeroTime) {
    const ImpulseSignal signal(3.0);
    EXPECT_DOUBLE_EQ(signal.value(0), 3.0);
    for (int tau = 1; tau <= 12; ++tau) {
        EXPECT_DOUBLE_EQ(signal.value(tau), 0.0) << "tau = " << tau;
    }
}

TEST(ImpulseSignalTest, NegativeTimeIsAlsoZero) {
    const ImpulseSignal signal(3.0);
    EXPECT_DOUBLE_EQ(signal.value(-1), 0.0);
}

TEST(ImpulseSignalTest, NameAndFormulaAreFilled) {
    const ImpulseSignal signal(3.0);
    EXPECT_EQ(signal.name(), "impulse");
    EXPECT_FALSE(signal.formula().empty());
}

TEST(HarmonicSignalTest, ZeroAtOrigin) {
    const HarmonicSignal signal(1.0, 1.0);
    EXPECT_DOUBLE_EQ(signal.value(0), 0.0);
}

TEST(HarmonicSignalTest, ValueMatchesSineFormula) {
    const double amplitude = 1.5;
    const double omega = 0.7;
    const HarmonicSignal signal(amplitude, omega);
    for (int tau = 0; tau <= 20; ++tau) {
        const double expected =
            amplitude * std::sin(omega * static_cast<double>(tau));
        EXPECT_NEAR(signal.value(tau), expected, 1e-12) << "tau = " << tau;
    }
}

TEST(HarmonicSignalTest, QuartetPeriodForQuarterPiFrequency) {
    const HarmonicSignal signal(1.0, kPi / 2.0);
    for (int tau = 0; tau <= 8; ++tau) {
        EXPECT_NEAR(signal.value(tau), signal.value(tau + 4), 1e-12)
            << "tau = " << tau;
    }
}

TEST(HarmonicSignalTest, ScaleChangesAmplitudeOnly) {
    const HarmonicSignal unit(1.0, 0.5);
    const HarmonicSignal scaled(4.0, 0.5);
    for (int tau = 0; tau <= 10; ++tau) {
        EXPECT_NEAR(scaled.value(tau), 4.0 * unit.value(tau), 1e-12);
    }
}

TEST(HarmonicSignalTest, NameAndFormulaAreFilled) {
    const HarmonicSignal signal;
    EXPECT_EQ(signal.name(), "harmonic");
    EXPECT_FALSE(signal.formula().empty());
}

// ======================= SignalFactory: разбор и создание ==================

TEST(SignalFactoryTest, ParsesEnglishNames) {
    EXPECT_EQ(SignalFactory::parse("step"), SignalType::Step);
    EXPECT_EQ(SignalFactory::parse("impulse"), SignalType::Impulse);
    EXPECT_EQ(SignalFactory::parse("harmonic"), SignalType::Harmonic);
}

TEST(SignalFactoryTest, ParsesRussianNames) {
    EXPECT_EQ(SignalFactory::parse("ступенчатое"), SignalType::Step);
    EXPECT_EQ(SignalFactory::parse("импульсное"), SignalType::Impulse);
    EXPECT_EQ(SignalFactory::parse("гармоническое"), SignalType::Harmonic);
}

TEST(SignalFactoryTest, RejectsUnknownSignalName) {
    EXPECT_THROW(SignalFactory::parse("ramp"), std::invalid_argument);
    EXPECT_THROW(SignalFactory::parse("STEP"), std::invalid_argument);
}

TEST(SignalFactoryTest, RejectsEmptySignalName) {
    EXPECT_THROW(SignalFactory::parse(""), std::invalid_argument);
}

TEST(SignalFactoryTest, CreatesExpectedConcreteSignalTypes) {
    const std::unique_ptr<InputSignal> step =
        SignalFactory::create(SignalType::Step, 2.0);
    const std::unique_ptr<InputSignal> impulse =
        SignalFactory::create(SignalType::Impulse, 3.0);
    const std::unique_ptr<InputSignal> harmonic =
        SignalFactory::create(SignalType::Harmonic, 4.0, 0.5);

    ASSERT_NE(dynamic_cast<StepSignal*>(step.get()), nullptr);
    ASSERT_NE(dynamic_cast<ImpulseSignal*>(impulse.get()), nullptr);
    ASSERT_NE(dynamic_cast<HarmonicSignal*>(harmonic.get()), nullptr);

    EXPECT_DOUBLE_EQ(step->value(5), 2.0);
    EXPECT_DOUBLE_EQ(impulse->value(0), 3.0);
    EXPECT_DOUBLE_EQ(impulse->value(5), 0.0);
    EXPECT_NEAR(harmonic->value(1), 4.0 * std::sin(0.5), 1e-12);
}

TEST(SignalFactoryTest, DefaultAmplitudeAndFrequencyAreOne) {
    const std::unique_ptr<InputSignal> harmonic =
        SignalFactory::create(SignalType::Harmonic);
    EXPECT_NEAR(harmonic->value(1), std::sin(1.0), 1e-12);
}

TEST(SignalFactoryTest, UnknownEnumFallsBackToStep) {
    const std::unique_ptr<InputSignal> signal =
        SignalFactory::create(static_cast<SignalType>(99), 2.0);
    ASSERT_NE(dynamic_cast<StepSignal*>(signal.get()), nullptr);
    EXPECT_DOUBLE_EQ(signal->value(7), 2.0);
}
