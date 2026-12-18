#include <gtest/gtest.h>

#include <cmath>
#include <memory>

#include "Model.h"
#include "Model1_1.h"
#include "Model2_5.h"
#include "Model3_9.h"
#include "ModelFactory.h"
#include "SignalFactory.h"
#include "StabilityAnalyzer.h"
#include "test_helpers.h"

namespace {

// 1. Первый шаг модели для разных коэффициентов и входов.
struct FirstStepCase {
    const char* id;
    double a;
    double b;
    double u;
    double dt;
};

class FirstStepParamTest
    : public ::testing::TestWithParam<FirstStepCase> {};

TEST_P(FirstStepParamTest, MatchesClosedFormFormula) {
    const FirstStepCase& c = GetParam();
    const std::unique_ptr<Model> model =
        ModelFactory::create(c.id, c.a, c.b);
    double expected = 0.0;
    const std::string id = c.id;
    if (id == "1.1") {
        expected = c.b * c.u;
    } else if (id == "2.5") {
        expected = (c.u == 0.0)
                       ? 0.0
                       : c.b * std::copysign(1.0, c.u) *
                             (1.0 - std::exp(-std::fabs(c.u)));
    } else {
        expected = c.dt * c.b * std::tanh(c.u);
    }
    EXPECT_NEAR(model->step(c.u, c.dt), expected, 1e-12);
}

INSTANTIATE_TEST_SUITE_P(
    VariantElevenSteps, FirstStepParamTest,
    ::testing::Values(
        FirstStepCase{"1.1", 0.8, 1.0, 1.0, 0.1},
        FirstStepCase{"1.1", 0.8, 1.0, 0.0, 0.1},
        FirstStepCase{"1.1", -0.5, 2.0, -1.5, 0.1},
        FirstStepCase{"2.5", 0.85, 1.2, 1.0, 0.1},
        FirstStepCase{"2.5", 0.85, 1.2, -2.5, 0.1},
        FirstStepCase{"2.5", 0.85, 1.2, 1e-3, 0.1},
        FirstStepCase{"3.9", 0.0, 1.0, 1.0, 0.1},
        FirstStepCase{"3.9", 0.0, 2.0, 0.5, 0.05},
        FirstStepCase{"3.9", 0.0, 1.0, -100.0, 0.1}));

// 2. Геометрическая прогрессия линейной модели.
struct LinearRecurrenceCase {
    double a;
    double b;
    double u;
    int n;
};

class LinearRecurrenceParamTest
    : public ::testing::TestWithParam<LinearRecurrenceCase> {};

TEST_P(LinearRecurrenceParamTest, MatchesGeometricSeries) {
    const LinearRecurrenceCase& c = GetParam();
    Model1_1 model(c.a, c.b);
    double actual = 0.0;
    for (int k = 0; k < c.n; ++k) {
        actual = model.step(c.u, 0.1);
    }
    const double expected =
        (c.n == 0)
            ? 0.0
            : c.b * c.u * (1.0 - std::pow(c.a, static_cast<double>(c.n))) /
                  (1.0 - c.a);
    EXPECT_NEAR(actual, expected, 1e-11);
}

INSTANTIATE_TEST_SUITE_P(
    LinearSeries, LinearRecurrenceParamTest,
    ::testing::Values(
        LinearRecurrenceCase{0.8, 1.0, 1.0, 0},
        LinearRecurrenceCase{0.8, 1.0, 1.0, 1},
        LinearRecurrenceCase{0.8, 1.0, 1.0, 5},
        LinearRecurrenceCase{0.8, 1.0, 1.0, 30},
        LinearRecurrenceCase{0.5, 2.0, -1.0, 10},
        LinearRecurrenceCase{-0.7, 1.0, 1.0, 11},
        LinearRecurrenceCase{0.0, 3.0, 2.0, 4}));

// 3. Три типа входных воздействий.
struct SignalCase {
    SignalType type;
    double amplitude;
    double omega;
};

class SignalSequenceParamTest
    : public ::testing::TestWithParam<SignalCase> {};

TEST_P(SignalSequenceParamTest, GeneratesExpectedSamples) {
    const SignalCase& c = GetParam();
    const std::unique_ptr<InputSignal> signal =
        SignalFactory::create(c.type, c.amplitude, c.omega);
    for (int tau = 0; tau <= 7; ++tau) {
        double expected = 0.0;
        switch (c.type) {
            case SignalType::Step:
                expected = c.amplitude;
                break;
            case SignalType::Impulse:
                expected = (tau == 0) ? c.amplitude : 0.0;
                break;
            case SignalType::Harmonic:
                expected = c.amplitude *
                           std::sin(c.omega * static_cast<double>(tau));
                break;
        }
        EXPECT_NEAR(signal->value(tau), expected, 1e-12) << "tau = " << tau;
    }
}

INSTANTIATE_TEST_SUITE_P(
    InputSignals, SignalSequenceParamTest,
    ::testing::Values(
        SignalCase{SignalType::Step, 2.0, 1.0},
        SignalCase{SignalType::Impulse, 3.5, 1.0},
        SignalCase{SignalType::Harmonic, 1.5, 1.0},
        SignalCase{SignalType::Harmonic, 2.0, 3.14159265358979323846 / 2.0},
        SignalCase{SignalType::Harmonic, -0.5, 0.25}));

// 4. Устойчивость по коэффициенту a.
struct StabilityParamCase {
    double a;
    bool stable;
};

class StabilityParamTest
    : public ::testing::TestWithParam<StabilityParamCase> {};

TEST_P(StabilityParamTest, AnalyzerAndModelsAgree) {
    const StabilityParamCase& c = GetParam();
    EXPECT_EQ(StabilityAnalyzer::isStableFirstOrder(c.a), c.stable);
    EXPECT_EQ(Model1_1(c.a, 1.0).isStable(), c.stable);
    EXPECT_EQ(Model2_5(c.a, 1.2).isStable(), c.stable);
}

INSTANTIATE_TEST_SUITE_P(
    StabilityCoefficients, StabilityParamTest,
    ::testing::Values(
        StabilityParamCase{-1.5, false},
        StabilityParamCase{-1.0, false},
        StabilityParamCase{-0.999, true},
        StabilityParamCase{-0.5, true},
        StabilityParamCase{0.0, true},
        StabilityParamCase{0.5, true},
        StabilityParamCase{0.999, true},
        StabilityParamCase{1.0, false},
        StabilityParamCase{1.5, false},
        StabilityParamCase{2.0, false}));

// 5. Метод Эйлера для Model 3.9.
struct EulerCase {
    double b;
    double u;
    double dt;
    int n;
};

class EulerParamTest : public ::testing::TestWithParam<EulerCase> {};

TEST_P(EulerParamTest, MatchesLinearTimeSolution) {
    const EulerCase& c = GetParam();
    Model3_9 model(c.b);
    double actual = 0.0;
    for (int step = 0; step < c.n; ++step) {
        actual = model.step(c.u, c.dt);
    }
    const double expected = static_cast<double>(c.n) * c.dt * c.b *
                            std::tanh(c.u);
    EXPECT_NEAR(actual, expected, 1e-12);
}

INSTANTIATE_TEST_SUITE_P(
    EulerSolutions, EulerParamTest,
    ::testing::Values(
        EulerCase{1.0, 1.0, 0.1, 1},
        EulerCase{1.0, 1.0, 0.1, 20},
        EulerCase{2.0, 0.5, 0.05, 10},
        EulerCase{1.5, -0.75, 0.02, 15},
        EulerCase{1.0, 0.0, 0.1, 10},
        EulerCase{1.0, 100.0, 0.1, 5},
        EulerCase{1.0, -100.0, 0.1, 5},
        EulerCase{-2.0, 0.25, 0.1, 8}));

// 6. Граничные значения нелинейности Model 2.5.
struct FrictionCase {
    double a;
    double b;
    double u;
};

class FrictionParamTest : public ::testing::TestWithParam<FrictionCase> {};

TEST_P(FrictionParamTest, FirstStepObeysBoundsAndSign) {
    const FrictionCase& c = GetParam();
    Model2_5 model(c.a, c.b);
    const double y = model.step(c.u, 0.1);

    if (c.u == 0.0) {
        EXPECT_DOUBLE_EQ(y, 0.0);
        return;
    }
    const double magnitude = std::fabs(c.b) * (1.0 - std::exp(-std::fabs(c.u)));
    EXPECT_LE(std::fabs(y), magnitude + 1e-12);
    EXPECT_GT(y * std::copysign(1.0, c.u), 0.0);
    EXPECT_GT(y * c.u, 0.0);
}

INSTANTIATE_TEST_SUITE_P(
    FrictionBoundaries, FrictionParamTest,
    ::testing::Values(
        FrictionCase{0.85, 1.2, -1e6},
        FrictionCase{0.85, 1.2, -10.0},
        FrictionCase{0.85, 1.2, -1.0},
        FrictionCase{0.85, 1.2, -1e-9},
        FrictionCase{0.85, 1.2, 0.0},
        FrictionCase{0.85, 1.2, 1e-9},
        FrictionCase{0.85, 1.2, 1.0},
        FrictionCase{0.85, 1.2, 10.0},
        FrictionCase{0.85, 1.2, 1e6}));

}  // namespace
