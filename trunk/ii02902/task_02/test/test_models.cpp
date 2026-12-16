#include <cmath>
#include <cstddef>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "ControlSignal.h"
#include "DiffEquations.h"
#include "LinearModels.h"
#include "NonLinearModels.h"
#include "SimulationEngine.h"
#include "StabilityAnalyzer.h"

namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr double kEulerE = 2.71828182845904523536;

class MockControlSignal : public ControlSignal {
public:
    MOCK_METHOD(double, sampleAt, (std::size_t tick), (const, override));
};

// =========================================================================
// 1. Model 1.2 (Linear System with Pure Control Delay k)
// =========================================================================

TEST(DelayedLinearModelSuite, MatchesHandCalculatedTrajectory) {
    // a = 0.5, b = 2.0, k = 2, y0 = 0.0, u = 1.0:
    // t=0: u[-2]=0 -> y1=0.0
    // t=1: u[-1]=0 -> y2=0.0
    // t=2: u[0]=1  -> y3=2.0
    // t=3: u[1]=1  -> y4=3.0
    // t=4: u[2]=1  -> y5=3.5
    DelayedLinearModel model(0.5, 2.0, 2, 0.0);
    EXPECT_EQ(model.title(), "Model 1.2");

    EXPECT_NEAR(model.nextValue(1.0), 0.0, 1e-12);
    EXPECT_NEAR(model.nextValue(1.0), 0.0, 1e-12);
    EXPECT_NEAR(model.nextValue(1.0), 2.0, 1e-12);
    EXPECT_NEAR(model.nextValue(1.0), 3.0, 1e-12);
    EXPECT_NEAR(model.nextValue(1.0), 3.5, 1e-12);
}

TEST(DelayedLinearModelSuite, RemainsAtRestForZeroInput) {
    DelayedLinearModel model(0.8, 1.5, 3, 0.0);
    for (int i = 0; i < 10; ++i) {
        EXPECT_NEAR(model.nextValue(0.0), 0.0, 1e-12);
    }
}

TEST(DelayedLinearModelSuite, RestoreInitialClearsDelayBuffer) {
    DelayedLinearModel model(0.5, 2.0, 1, 1.0);
    EXPECT_NEAR(model.nextValue(3.0), 0.5, 1e-12);
    EXPECT_NEAR(model.nextValue(0.0), 6.25, 1e-12);

    model.restoreInitial();
    EXPECT_NEAR(model.nextValue(0.0), 0.5, 1e-12);
    EXPECT_NEAR(model.nextValue(0.0), 0.25, 1e-12);
}

TEST(DelayedLinearModelSuite, RejectsInvalidArguments) {
    const double nanVal = std::numeric_limits<double>::quiet_NaN();
    const double infVal = std::numeric_limits<double>::infinity();

    EXPECT_THROW(DelayedLinearModel(nanVal, 1.0, 1), std::invalid_argument);
    EXPECT_THROW(DelayedLinearModel(0.5, infVal, 1), std::invalid_argument);
    EXPECT_THROW(DelayedLinearModel(0.5, 1.0, 1, nanVal), std::invalid_argument);
    EXPECT_THROW(DelayedLinearModel(0.5, 1.0, 0), std::invalid_argument);

    DelayedLinearModel validModel(0.5, 1.0, 1);
    EXPECT_THROW((void)validModel.nextValue(nanVal), std::invalid_argument);
}

// =========================================================================
// 2. Model 2.4 (Logarithmic Multi-Variable Interaction)
// =========================================================================

TEST(LogCosineModelSuite, MatchesHandCalculatedSteps) {
    // a = 0.5, b = 1.0, y0 = 0.0
    // t=0, u = e - 1: y1 = 0 + 1 * ln(1 + e - 1) = 1.0
    // t=1, u = 0:     y2 = 0.5 * 1.0 * cos(1.0) + 0 = 0.5 * cos(1.0)
    LogCosineModel model(0.5, 1.0, 0.0);
    EXPECT_EQ(model.title(), "Model 2.4");

    EXPECT_NEAR(model.nextValue(kEulerE - 1.0), 1.0, 1e-12);
    EXPECT_NEAR(model.nextValue(0.0), 0.5 * std::cos(1.0), 1e-12);
}

TEST(LogCosineModelSuite, BoundaryPointsOfCosineAndZeroInput) {
    // At y0 = pi/2, cos(y0) == 0 -> feedback term vanishes completely
    LogCosineModel atHalfPi(2.5, 1.0, kPi / 2.0);
    EXPECT_NEAR(atHalfPi.nextValue(0.0), 0.0, 1e-12);

    // At y0 = pi, cos(y0) == -1 -> feedback flips sign to -a * pi
    LogCosineModel atPi(0.5, 1.0, kPi);
    EXPECT_NEAR(atPi.nextValue(0.0), -0.5 * kPi, 1e-12);

    // Zero rest invariant
    LogCosineModel atZero(0.9, 1.2, 0.0);
    EXPECT_NEAR(atZero.nextValue(0.0), 0.0, 1e-12);
}

TEST(LogCosineModelSuite, EvenSymmetryInControlInput) {
    LogCosineModel positiveDrive(0.4, 1.5, 0.5);
    LogCosineModel negativeDrive(0.4, 1.5, 0.5);

    EXPECT_NEAR(positiveDrive.nextValue(3.5), negativeDrive.nextValue(-3.5), 1e-12);
    EXPECT_NEAR(positiveDrive.nextValue(10.0), negativeDrive.nextValue(-10.0), 1e-12);
}

TEST(LogCosineModelSuite, RestoreInitialResetsState) {
    LogCosineModel model(0.5, 1.0, 0.0);
    const double firstRun = model.nextValue(2.0);
    (void)model.nextValue(5.0);

    model.restoreInitial();
    EXPECT_NEAR(model.nextValue(2.0), firstRun, 1e-12);
}

TEST(LogCosineModelSuite, RejectsNonFiniteArguments) {
    const double nanVal = std::numeric_limits<double>::quiet_NaN();
    const double infVal = std::numeric_limits<double>::infinity();

    EXPECT_THROW(LogCosineModel(nanVal, 1.0), std::invalid_argument);
    EXPECT_THROW(LogCosineModel(0.5, infVal), std::invalid_argument);
    EXPECT_THROW(LogCosineModel(0.5, 1.0, nanVal), std::invalid_argument);

    LogCosineModel validModel(0.5, 1.0);
    EXPECT_THROW((void)validModel.nextValue(infVal), std::invalid_argument);
}

// =========================================================================
// 3. Model 3.6 (Cubic Growth and Control, Euler Integration)
// =========================================================================

TEST(CubicEulerModelSuite, MatchesHandCalculatedSteps) {
    // a = 0.5, b = 1.0, dt = 0.1, y0 = 1.0, u = 2.0:
    // y1 = 1.0 + 0.1 * (0.5 * 1.0^3 + 2.0) = 1.25
    // y2 = 1.25 + 0.1 * (0.5 * 1.25^3 + 2.0) = 1.54765625
    CubicEulerModel model(0.5, 1.0, 0.1, 1.0);
    EXPECT_EQ(model.title(), "Model 3.6");

    EXPECT_NEAR(model.nextValue(2.0), 1.25, 1e-12);
    EXPECT_NEAR(model.nextValue(2.0), 1.54765625, 1e-12);
}

TEST(CubicEulerModelSuite, MatchesAnalyticalLinearAndCubicDecay) {
    // Case A: a = 0 -> dy/dt = b * u => y(t) = y0 + b * u * t (exact for Euler)
    CubicEulerModel linearLimit(0.0, 2.0, 0.05, 1.0);
    double yLinear = 1.0;
    for (int i = 0; i < 20; ++i) {
        yLinear = linearLimit.nextValue(3.0);
    }
    EXPECT_NEAR(yLinear, 1.0 + 2.0 * 3.0 * 1.0, 1e-11);

    // Case B: u = 0, a = -1.0, y0 = 1.0 -> dy/dt = -y^3 => y(t) = 1 / sqrt(1 + 2t)
    CubicEulerModel cubicDecay(-1.0, 0.0, 0.001, 1.0);
    double yCubic = 1.0;
    for (int i = 0; i < 1000; ++i) {
        yCubic = cubicDecay.nextValue(0.0);
    }
    const double analyticalAtOne = 1.0 / std::sqrt(3.0);
    EXPECT_NEAR(yCubic, analyticalAtOne, 2e-3);
}

TEST(CubicEulerModelSuite, RemainsAtRestForZeroInput) {
    CubicEulerModel model(-0.5, 2.0, 0.1, 0.0);
    for (int i = 0; i < 10; ++i) {
        EXPECT_NEAR(model.nextValue(0.0), 0.0, 1e-12);
    }
}

TEST(CubicEulerModelSuite, RestoreInitialResetsState) {
    CubicEulerModel model(0.2, 1.0, 0.1, 0.5);
    const double firstStep = model.nextValue(1.0);
    (void)model.nextValue(2.0);

    model.restoreInitial();
    EXPECT_NEAR(model.nextValue(1.0), firstStep, 1e-12);
}

TEST(CubicEulerModelSuite, RejectsInvalidStepAndNonFiniteValues) {
    const double nanVal = std::numeric_limits<double>::quiet_NaN();

    EXPECT_THROW(CubicEulerModel(0.1, 1.0, 0.0), std::invalid_argument);
    EXPECT_THROW(CubicEulerModel(0.1, 1.0, -0.1), std::invalid_argument);
    EXPECT_THROW(CubicEulerModel(nanVal, 1.0, 0.1), std::invalid_argument);
    EXPECT_THROW(CubicEulerModel(0.1, 1.0, 0.1, nanVal), std::invalid_argument);

    CubicEulerModel validModel(0.1, 1.0, 0.1);
    EXPECT_THROW((void)validModel.nextValue(nanVal), std::invalid_argument);
}

// =========================================================================
// 4. StabilityAnalyzer (Z-plane Criterion for Model 1.2)
// =========================================================================

TEST(StabilityAnalyzerSuite, EvaluatesStableParametersWithoutWarning) {
    std::ostringstream logStream;
    EXPECT_TRUE(StabilityAnalyzer::isStable(0.6));
    EXPECT_TRUE(StabilityAnalyzer::verifyAndWarn(0.6, 2, logStream));
    EXPECT_TRUE(logStream.str().empty());
}

TEST(StabilityAnalyzerSuite, DetectsBoundaryUnitCircleAndWarns) {
    std::ostringstream posLog;
    EXPECT_FALSE(StabilityAnalyzer::isStable(1.0));
    EXPECT_FALSE(StabilityAnalyzer::verifyAndWarn(1.0, 1, posLog));
    EXPECT_NE(posLog.str().find("boundary"), std::string::npos);

    std::ostringstream negLog;
    EXPECT_FALSE(StabilityAnalyzer::verifyAndWarn(-1.0, 3, negLog));
    EXPECT_NE(negLog.str().find("[WARNING]"), std::string::npos);
}

TEST(StabilityAnalyzerSuite, DetectsUnstableDivergentSystemAndWarns) {
    std::ostringstream logStream;
    EXPECT_FALSE(StabilityAnalyzer::isStable(1.25));
    EXPECT_FALSE(StabilityAnalyzer::verifyAndWarn(1.25, 2, logStream));
    EXPECT_NE(logStream.str().find("UNSTABLE"), std::string::npos);
}

TEST(StabilityAnalyzerSuite, HandlesInvalidInputsSafely) {
    const double nanVal = std::numeric_limits<double>::quiet_NaN();
    EXPECT_FALSE(StabilityAnalyzer::isStable(nanVal));
    EXPECT_THROW((void)StabilityAnalyzer::evaluate(nanVal, 1), std::invalid_argument);
    EXPECT_THROW((void)StabilityAnalyzer::evaluate(0.5, 0), std::invalid_argument);

    std::ostringstream logStream;
    EXPECT_FALSE(StabilityAnalyzer::verifyAndWarn(nanVal, 1, logStream));
    EXPECT_NE(logStream.str().find("[WARNING]"), std::string::npos);

    std::ostringstream zeroDelayLog;
    EXPECT_FALSE(StabilityAnalyzer::verifyAndWarn(0.5, 0, zeroDelayLog));
    EXPECT_NE(zeroDelayLog.str().find("[WARNING]"), std::string::npos);
}

TEST(StabilityAnalyzerSuite, ReportsCorrectPoleMultiplicity) {
    const StabilityReport report = StabilityAnalyzer::evaluate(-0.4, 4);
    EXPECT_NEAR(report.dominantPole, -0.4, 1e-12);
    EXPECT_EQ(report.delayMultiplicity, 4U);
    EXPECT_TRUE(report.isAsymptoticallyStable);
    EXPECT_FALSE(report.isOnBoundary);
}

// =========================================================================
// 5. Google Mock Tests (Step, Impulse, Harmonic Control Modes)
// =========================================================================

TEST(SimulationMockSuite, StepControlViaMock) {
    DelayedLinearModel model(0.5, 2.0, 2, 0.0);
    MockControlSignal mockSignal;

    EXPECT_CALL(mockSignal, sampleAt(::testing::_))
        .Times(4)
        .WillRepeatedly(::testing::Return(1.0));

    const auto trace = SimulationRunner::execute(model, mockSignal, 4);
    ASSERT_EQ(trace.size(), 4U);
    EXPECT_NEAR(trace[0].output, 0.0, 1e-12);
    EXPECT_NEAR(trace[1].output, 0.0, 1e-12);
    EXPECT_NEAR(trace[2].output, 2.0, 1e-12);
    EXPECT_NEAR(trace[3].output, 3.0, 1e-12);
}

TEST(SimulationMockSuite, ImpulseControlViaMock) {
    DelayedLinearModel model(0.5, 2.0, 1, 0.0);
    MockControlSignal mockSignal;

    EXPECT_CALL(mockSignal, sampleAt(0)).WillOnce(::testing::Return(1.0));
    EXPECT_CALL(mockSignal, sampleAt(1)).WillOnce(::testing::Return(0.0));
    EXPECT_CALL(mockSignal, sampleAt(2)).WillOnce(::testing::Return(0.0));
    EXPECT_CALL(mockSignal, sampleAt(3)).WillOnce(::testing::Return(0.0));

    const auto trace = SimulationRunner::execute(model, mockSignal, 4);
    ASSERT_EQ(trace.size(), 4U);
    EXPECT_NEAR(trace[0].output, 0.0, 1e-12);
    EXPECT_NEAR(trace[1].output, 2.0, 1e-12);
    EXPECT_NEAR(trace[2].output, 1.0, 1e-12);
    EXPECT_NEAR(trace[3].output, 0.5, 1e-12);
}

TEST(SimulationMockSuite, HarmonicControlViaMock) {
    LogCosineModel model(0.0, 1.0, 0.0);
    MockControlSignal mockSignal;

    EXPECT_CALL(mockSignal, sampleAt(::testing::_))
        .Times(4)
        .WillRepeatedly(::testing::Invoke([](std::size_t tick) {
            return std::sin(static_cast<double>(tick));
        }));

    const auto trace = SimulationRunner::execute(model, mockSignal, 4);
    ASSERT_EQ(trace.size(), 4U);
    for (std::size_t t = 0; t < 4; ++t) {
        const double expected = std::log1p(std::abs(std::sin(static_cast<double>(t))));
        EXPECT_NEAR(trace[t].output, expected, 1e-12);
    }
}

// =========================================================================
// 6. Real Signal Generators & SimulationRunner Validation
// =========================================================================

TEST(SignalGeneratorsSuite, GeneratesExpectedWaveforms) {
    ConstantDrive step(2.5);
    EXPECT_NEAR(step.sampleAt(0), 2.5, 1e-12);
    EXPECT_NEAR(step.sampleAt(7), 2.5, 1e-12);

    UnitImpulseDrive impulse(3.0);
    EXPECT_NEAR(impulse.sampleAt(0), 3.0, 1e-12);
    EXPECT_NEAR(impulse.sampleAt(1), 0.0, 1e-12);

    SineWaveDrive sine(2.0, 0.5);
    EXPECT_NEAR(sine.sampleAt(0), 0.0, 1e-12);
    EXPECT_NEAR(sine.sampleAt(2), 2.0 * std::sin(1.0), 1e-12);
}

TEST(SignalGeneratorsSuite, RejectsInvalidParametersAndZeroSteps) {
    const double nanVal = std::numeric_limits<double>::quiet_NaN();
    const double infVal = std::numeric_limits<double>::infinity();

    EXPECT_THROW(ConstantDrive{nanVal}, std::invalid_argument);
    EXPECT_THROW(UnitImpulseDrive{infVal}, std::invalid_argument);
    EXPECT_THROW(SineWaveDrive(nanVal, 1.0), std::invalid_argument);
    EXPECT_THROW(SineWaveDrive(1.0, infVal), std::invalid_argument);

    DelayedLinearModel model(0.5, 1.0, 1);
    ConstantDrive signal(1.0);
    EXPECT_THROW((void)SimulationRunner::execute(model, signal, 0), std::invalid_argument);
}

// =========================================================================
// 7. Parameterized Tests (TEST_P): Convergence of Model 1.2
// =========================================================================

struct ConvergenceCase {
    double a;
    double b;
    std::size_t delayK;
    double stepInput;
    double expectedSteadyState;
};

class DelayModelConvergenceParamTest : public ::testing::TestWithParam<ConvergenceCase> {};

TEST_P(DelayModelConvergenceParamTest, ConvergesToTheoreticalSteadyState) {
    const auto& p = GetParam();
    DelayedLinearModel model(p.a, p.b, p.delayK, 0.0);
    ConstantDrive drive(p.stepInput);

    const auto trace = SimulationRunner::execute(model, drive, 120);
    ASSERT_FALSE(trace.empty());
    EXPECT_NEAR(trace.back().output, p.expectedSteadyState, 1e-6);
}

INSTANTIATE_TEST_SUITE_P(
    StableDelayCases,
    DelayModelConvergenceParamTest,
    ::testing::Values(
        ConvergenceCase{0.5, 1.5, 1, 2.0, 6.0},
        ConvergenceCase{0.7, 0.6, 2, 1.0, 2.0},
        ConvergenceCase{-0.5, 3.0, 3, 1.0, 2.0},
        ConvergenceCase{0.25, 1.5, 4, 2.0, 4.0}
    )
);

// =========================================================================
// 8. Parameterized Tests (TEST_P): Z-plane Stability Regions
// =========================================================================

struct ZPlaneCase {
    double coeffA;
    bool expectedStable;
};

class StabilityRegionParamTest : public ::testing::TestWithParam<ZPlaneCase> {};

TEST_P(StabilityRegionParamTest, ClassifiesZPlaneRegionsCorrectly) {
    const auto& c = GetParam();
    EXPECT_EQ(StabilityAnalyzer::isStable(c.coeffA), c.expectedStable);
}

INSTANTIATE_TEST_SUITE_P(
    ZPlanePoints,
    StabilityRegionParamTest,
    ::testing::Values(
        ZPlaneCase{0.0, true},
        ZPlaneCase{0.5, true},
        ZPlaneCase{-0.95, true},
        ZPlaneCase{1.0, false},
        ZPlaneCase{-1.0, false},
        ZPlaneCase{1.05, false},
        ZPlaneCase{-2.5, false}
    )
);

} // namespace