#include <cmath>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "DiffEquations.h"
#include "ISignalSource.h"
#include "LinearModels.h"
#include "NonLinearModels.h"
#include "Simulation.h"
#include "StabilityAnalyzer.h"

using ::testing::_;
using ::testing::Gt;
using ::testing::Return;

// ============================================================================
// 1. Тесты линейной модели (Model 1.8)
// ============================================================================

TEST(LinearModelTest, MatchesHandCalculatedValues) {
    // y(t+1) = 0.5*y(t) + 0.2*y(t-1) + 0.4*u(t) + 0.1*u(t-1), y0 = 0, u = 1
    Model1_8 model(0.5, 0.2, 0.4, 0.1, 0.0);

    EXPECT_EQ(model.getName(), "Model 1.8");
    EXPECT_NEAR(model.step(1.0), 0.4, 1e-9);
    EXPECT_NEAR(model.step(1.0), 0.7, 1e-9);
    EXPECT_NEAR(model.step(1.0), 0.93, 1e-9);
    EXPECT_NEAR(model.step(1.0), 1.105, 1e-9);
}

TEST(LinearModelTest, StaysAtRestForZeroInputAndZeroInitialState) {
    Model1_8 model(0.5, 0.2, 0.4, 0.1, 0.0);
    for (int i = 0; i < 10; ++i) {
        EXPECT_DOUBLE_EQ(model.step(0.0), 0.0);
    }
}

TEST(LinearModelTest, ResetRestoresInitialConditions) {
    Model1_8 model(0.5, 0.2, 0.4, 0.1, 2.0);
    double firstRunStep0 = model.step(1.0);
    model.step(1.0);
    model.reset();
    double secondRunStep0 = model.step(1.0);

    EXPECT_NEAR(firstRunStep0, secondRunStep0, 1e-12);
}

TEST(LinearModelTest, RejectsNonFiniteInputsAndParameters) {
    double nanVal = std::numeric_limits<double>::quiet_NaN();
    double infVal = std::numeric_limits<double>::infinity();

    EXPECT_THROW(Model1_8(nanVal, 0.2, 0.4, 0.1), std::invalid_argument);
    EXPECT_THROW(Model1_8(0.5, infVal, 0.4, 0.1), std::invalid_argument);

    Model1_8 validModel(0.5, 0.2, 0.4, 0.1);
    EXPECT_THROW(validModel.step(nanVal), std::invalid_argument);
}

// ============================================================================
// 2. Параметризованные тесты сходимости Model 1.8 (TEST_P)
// ============================================================================

struct ConvergenceCase {
    double a1;
    double a2;
    double b1;
    double b2;
    double uConst;
    double expectedSteadyY;
};

class LinearModelConvergenceTest : public ::testing::TestWithParam<ConvergenceCase> {};

TEST_P(LinearModelConvergenceTest, ConvergesToTheoreticalSteadyState) {
    const ConvergenceCase& cfg = GetParam();
    ASSERT_TRUE(StabilityAnalyzer::isStable(cfg.a1, cfg.a2));

    Model1_8 model(cfg.a1, cfg.a2, cfg.b1, cfg.b2, 0.0);
    double lastY = 0.0;
    for (int t = 0; t < 150; ++t) {
        lastY = model.step(cfg.uConst);
    }

    EXPECT_NEAR(lastY, cfg.expectedSteadyY, 1e-5);
}

INSTANTIATE_TEST_SUITE_P(
    StableParameterSets,
    LinearModelConvergenceTest,
    ::testing::Values(
        // y* = (b1 + b2) * u / (1 - a1 - a2)
        ConvergenceCase{0.5, 0.2, 0.4, 0.1, 1.0, 5.0 / 3.0},
        ConvergenceCase{0.6, -0.25, 0.5, 0.15, 2.0, 2.0},
        ConvergenceCase{0.0, 0.5, 0.3, 0.2, 1.0, 1.0},
        ConvergenceCase{-0.4, 0.2, 0.6, 0.6, 1.0, 1.0}
    )
);

// ============================================================================
// 3. Тесты нелинейной модели (Model 2.10) — точность и граничные значения
// ============================================================================

TEST(NonLinearModelTest, MatchesHandCalculatedValues) {
    // y(t+1) = 0.6 * tanh(y(t)) + 0.4 * u(t)^3
    Model2_10 model(0.6, 0.4, 0.0);

    EXPECT_EQ(model.getName(), "Model 2.10");
    EXPECT_NEAR(model.step(1.0), 0.4, 1e-9);
    EXPECT_NEAR(model.step(0.0), 0.227969377, 1e-6);
}

TEST(NonLinearModelTest, BoundarySaturationOfHyperbolicTangent) {
    // При больших |y| функция tanh(y) выходит на верхнюю/нижнюю границу насыщения (+1 / -1)
    Model2_10 upperBoundModel(0.8, 0.5, 100.0);
    Model2_10 lowerBoundModel(0.8, 0.5, -100.0);

    EXPECT_NEAR(upperBoundModel.step(0.0), 0.8, 1e-12);
    EXPECT_NEAR(lowerBoundModel.step(0.0), -0.8, 1e-12);
}

TEST(NonLinearModelTest, PreservesOddSymmetryAndZeroEquilibrium) {
    Model2_10 restModel(0.6, 0.4, 0.0);
    EXPECT_DOUBLE_EQ(restModel.step(0.0), 0.0);

    Model2_10 posModel(0.6, 0.4, 0.0);
    Model2_10 negModel(0.6, 0.4, 0.0);
    double yPos = posModel.step(2.0);
    double yNeg = negModel.step(-2.0);
    EXPECT_NEAR(yPos, -yNeg, 1e-12);
}

TEST(NonLinearModelTest, ResetRestoresInitialValue) {
    Model2_10 model(0.6, 0.4, 1.5);
    double step0First = model.step(1.0);
    model.step(2.0);
    model.reset();
    double step0Second = model.step(1.0);

    EXPECT_NEAR(step0First, step0Second, 1e-12);
}

TEST(NonLinearModelTest, RejectsNonFiniteInputsAndParameters) {
    double nanVal = std::numeric_limits<double>::quiet_NaN();
    EXPECT_THROW(Model2_10(nanVal, 0.4), std::invalid_argument);

    Model2_10 validModel(0.6, 0.4);
    EXPECT_THROW(validModel.step(nanVal), std::invalid_argument);
}

// ============================================================================
// 4. Тесты дифференциального уравнения (Model 3.2) — метод Эйлера
// ============================================================================

TEST(DiffEquationTest, EulerIntegrationMatchesAnalyticalSolution) {
    // dy/dt = b * u => точное аналитическое решение при u = const: y(t) = y0 + b * u * t
    const double b = 2.5;
    const double dt = 0.1;
    const double y0 = 1.0;
    const double uConst = 3.0;
    const int steps = 20;

    Model3_2 model(b, dt, y0);
    EXPECT_EQ(model.getName(), "Model 3.2");

    double yNumeric = y0;
    for (int i = 0; i < steps; ++i) {
        yNumeric = model.step(uConst);
    }

    double tFinal = steps * dt;
    double yAnalytical = y0 + b * uConst * tFinal;
    EXPECT_NEAR(yNumeric, yAnalytical, 1e-9);
}

TEST(DiffEquationTest, StaysAtRestForZeroInput) {
    Model3_2 model(0.5, 0.1, 0.0);
    for (int i = 0; i < 10; ++i) {
        EXPECT_DOUBLE_EQ(model.step(0.0), 0.0);
    }
}

TEST(DiffEquationTest, ResetRestoresInitialState) {
    Model3_2 model(1.0, 0.2, 5.0);
    model.step(2.0);
    model.reset();
    EXPECT_NEAR(model.step(0.0), 5.0, 1e-12);
}

TEST(DiffEquationTest, RejectsInvalidTimeStepAndNonFiniteValues) {
    double nanVal = std::numeric_limits<double>::quiet_NaN();
    EXPECT_THROW(Model3_2(1.0, 0.0), std::invalid_argument);
    EXPECT_THROW(Model3_2(1.0, -0.1), std::invalid_argument);
    EXPECT_THROW(Model3_2(nanVal, 0.1), std::invalid_argument);

    Model3_2 validModel(1.0, 0.1);
    EXPECT_THROW(validModel.step(nanVal), std::invalid_argument);
}

// ============================================================================
// 5. Тесты модуля анализа устойчивости (StabilityAnalyzer)
// ============================================================================

TEST(StabilityAnalyzerTest, ComputesComplexConjugateRootsAccurately) {
    // z^2 - 0.6*z + 0.25 = 0 => z = 0.3 +- 0.4i, |z| = 0.5
    auto roots = StabilityAnalyzer::computeRoots(0.6, -0.25);

    EXPECT_NEAR(roots.first.real(), 0.3, 1e-9);
    EXPECT_NEAR(roots.first.imag(), 0.4, 1e-9);
    EXPECT_NEAR(roots.second.real(), 0.3, 1e-9);
    EXPECT_NEAR(roots.second.imag(), -0.4, 1e-9);
    EXPECT_NEAR(std::abs(roots.first), 0.5, 1e-9);
}

TEST(StabilityAnalyzerTest, StableSystemReturnsTrueWithoutWarning) {
    std::ostringstream oss;
    bool result = StabilityAnalyzer::checkAndWarn(0.5, 0.2, oss);

    EXPECT_TRUE(result);
    EXPECT_TRUE(oss.str().empty());
}

TEST(StabilityAnalyzerTest, BoundaryUnitCircleReturnsFalseAndWarns) {
    std::ostringstream oss;
    // z^2 + 1 = 0 => z = +-i, |z| = 1 (граница устойчивости)
    bool result = StabilityAnalyzer::checkAndWarn(0.0, -1.0, oss);

    EXPECT_FALSE(result);
    EXPECT_NE(oss.str().find("STABILITY BOUNDARY"), std::string::npos);
}

TEST(StabilityAnalyzerTest, UnstableSystemReturnsFalseAndWarns) {
    std::ostringstream oss;
    // a1 = 1.5, a2 = 0.2 => |z1| > 1 (расходящийся процесс)
    bool result = StabilityAnalyzer::checkAndWarn(1.5, 0.2, oss);

    EXPECT_FALSE(result);
    EXPECT_NE(oss.str().find("UNSTABLE"), std::string::npos);
}

TEST(StabilityAnalyzerTest, HandlesNonFiniteCoefficientsSafely) {
    double nanVal = std::numeric_limits<double>::quiet_NaN();
    EXPECT_THROW(StabilityAnalyzer::computeRoots(nanVal, 0.1), std::invalid_argument);
    EXPECT_FALSE(StabilityAnalyzer::isStable(nanVal, 0.1));

    std::ostringstream oss;
    EXPECT_FALSE(StabilityAnalyzer::checkAndWarn(nanVal, 0.1, oss));
    EXPECT_NE(oss.str().find("[WARNING]"), std::string::npos);
}

// Параметризованный тест Z-плоскости (TEST_P)
struct StabilityCase {
    double a1;
    double a2;
    bool expectedStable;
};

class StabilityZPlaneParamTest : public ::testing::TestWithParam<StabilityCase> {};

TEST_P(StabilityZPlaneParamTest, ClassifiesZPlaneRegionsCorrectly) {
    const StabilityCase& cfg = GetParam();
    EXPECT_EQ(StabilityAnalyzer::isStable(cfg.a1, cfg.a2), cfg.expectedStable);
}

INSTANTIATE_TEST_SUITE_P(
    ZPlaneRegions,
    StabilityZPlaneParamTest,
    ::testing::Values(
        StabilityCase{0.5, 0.2, true},    // Устойчивые вещественные корни
        StabilityCase{0.6, -0.25, true},  // Устойчивые комплексные корни (|z| = 0.5)
        StabilityCase{1.0, 0.0, false},   // Граница |z| = 1 (z = +1)
        StabilityCase{-1.0, 0.0, false},  // Граница |z| = 1 (z = -1)
        StabilityCase{0.0, -1.0, false},  // Граница |z| = 1 (z = +-i)
        StabilityCase{1.2, 0.3, false}    // Неустойчивые корни (|z| > 1)
    )
);

// ============================================================================
// 6. Тесты режимов управления через Google Mock (MOCK_METHOD) и Simulation
// ============================================================================

class MockSignalSource : public ISignalSource {
public:
    MOCK_METHOD(double, getSignal, (int stepIndex), (const, override));
};

TEST(SimulationMockTest, StepControlModeViaGoogleMock) {
    Model1_8 model(0.5, 0.2, 0.4, 0.1, 0.0);
    MockSignalSource mockSignal;

    EXPECT_CALL(mockSignal, getSignal(_))
        .Times(4)
        .WillRepeatedly(Return(1.0));

    auto points = runSimulation(model, mockSignal, 4);

    ASSERT_EQ(points.size(), 4U);
    EXPECT_NEAR(points[0].y, 0.4, 1e-9);
    EXPECT_NEAR(points[1].y, 0.7, 1e-9);
    EXPECT_NEAR(points[2].y, 0.93, 1e-9);
    EXPECT_NEAR(points[3].y, 1.105, 1e-9);
}

TEST(SimulationMockTest, ImpulseControlModeViaGoogleMock) {
    Model2_10 model(0.6, 0.4, 0.0);
    MockSignalSource mockSignal;

    EXPECT_CALL(mockSignal, getSignal(0))
        .WillOnce(Return(1.0));
    EXPECT_CALL(mockSignal, getSignal(Gt(0)))
        .Times(3)
        .WillRepeatedly(Return(0.0));

    auto points = runSimulation(model, mockSignal, 4);

    ASSERT_EQ(points.size(), 4U);
    EXPECT_DOUBLE_EQ(points[0].u, 1.0);
    EXPECT_NEAR(points[0].y, 0.4, 1e-9);
    EXPECT_DOUBLE_EQ(points[1].u, 0.0);
    EXPECT_NEAR(points[1].y, 0.227969377, 1e-6);
    EXPECT_LT(points[3].y, points[1].y);
}

TEST(SimulationMockTest, HarmonicControlModeViaGoogleMock) {
    Model3_2 model(0.5, 0.1, 0.0);
    MockSignalSource mockSignal;

    EXPECT_CALL(mockSignal, getSignal(_))
        .Times(4)
        .WillRepeatedly([](int t) { return std::sin(static_cast<double>(t)); });

    auto points = runSimulation(model, mockSignal, 4);

    ASSERT_EQ(points.size(), 4U);
    double expectedFinalY = 0.05 * (std::sin(0.0) + std::sin(1.0) + std::sin(2.0) + std::sin(3.0));
    EXPECT_NEAR(points[3].y, expectedFinalY, 1e-9);
}

TEST(SimulationRealSignalsTest, GeneratesExpectedSignalValues) {
    StepSignal stepSig(2.5);
    EXPECT_DOUBLE_EQ(stepSig.getSignal(0), 2.5);
    EXPECT_DOUBLE_EQ(stepSig.getSignal(10), 2.5);

    ImpulseSignal impSig(3.0);
    EXPECT_DOUBLE_EQ(impSig.getSignal(0), 3.0);
    EXPECT_DOUBLE_EQ(impSig.getSignal(1), 0.0);

    HarmonicSignal harmSig(2.0, 1.0);
    EXPECT_NEAR(harmSig.getSignal(0), 0.0, 1e-12);
    EXPECT_NEAR(harmSig.getSignal(1), 2.0 * std::sin(1.0), 1e-12);
}

TEST(SimulationRealSignalsTest, RejectsInvalidSignalParametersAndStepCount) {
    double nanVal = std::numeric_limits<double>::quiet_NaN();
EXPECT_THROW(StepSignal{nanVal}, std::invalid_argument);
    EXPECT_THROW(ImpulseSignal{nanVal}, std::invalid_argument);
    EXPECT_THROW(HarmonicSignal(nanVal, 1.0), std::invalid_argument);
    EXPECT_THROW(HarmonicSignal(1.0, nanVal), std::invalid_argument);

    Model3_2 model(0.5, 0.1);
    StepSignal stepSig(1.0);
    EXPECT_THROW(runSimulation(model, stepSig, 0), std::invalid_argument);
    EXPECT_THROW(runSimulation(model, stepSig, -5), std::invalid_argument);
}