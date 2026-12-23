#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <cmath>
#include <complex>
#include <memory>
#include <sstream>

#include "Model.h"
#include "Model1_6.h"
#include "Model2_10.h"
#include "Model3_4.h"
#include "StabilityAnalyzer.h"
#include "SignalSimulator.h"

using ::testing::_;
using ::testing::Return;
using ::testing::Invoke;

class MockSignalSource : public SignalSource {
public:
    MOCK_METHOD(double, getSignal, (InputType type, int step), (const, override));
};

TEST(StabilityAnalyzerTest, ZeroCoefficientsGiveTripleZeroRootAndStable) {
    StabilityAnalyzer analyzer(0.0, 0.0, 0.0);
    auto roots = analyzer.getCharacteristicRoots();
    ASSERT_EQ(roots.size(), 3u);
    for (const auto& r : roots) {
        EXPECT_NEAR(std::abs(r), 0.0, 1e-9);
    }
    EXPECT_TRUE(analyzer.isStable());
}

TEST(StabilityAnalyzerTest, DistinctRealRootsInsideUnitCircleAreStable) {
    StabilityAnalyzer analyzer(0.6, -0.03, -0.01);
    EXPECT_TRUE(analyzer.isStable());
    for (const auto& r : analyzer.getCharacteristicRoots()) {
        EXPECT_LT(std::abs(r), 1.0);
    }
}

TEST(StabilityAnalyzerTest, ComplexConjugateRootsInsideUnitCircleAreStable) {
    StabilityAnalyzer analyzer(1.1, -0.55, 0.125);
    EXPECT_TRUE(analyzer.isStable());
}

TEST(StabilityAnalyzerTest, RealRootOutsideUnitCircleIsUnstable) {
    StabilityAnalyzer analyzer(1.5, -0.38, 0.024);
    EXPECT_FALSE(analyzer.isStable());
}

TEST(StabilityAnalyzerTest, ComplexRootsOutsideUnitCircleAreUnstable) {
    StabilityAnalyzer analyzer(1.8, -1.6, 0.256);
    EXPECT_FALSE(analyzer.isStable());
}

TEST(StabilityAnalyzerTest, PositiveUnitCircleBoundaryRootIsUnstable) {
    StabilityAnalyzer analyzer(1.0, 0.0, 0.0);
    EXPECT_FALSE(analyzer.isStable());
}

TEST(StabilityAnalyzerTest, NegativeUnitCircleBoundaryRootIsUnstable) {
    StabilityAnalyzer analyzer(-1.0, 0.0, 0.0);
    EXPECT_FALSE(analyzer.isStable());
}

TEST(StabilityAnalyzerTest, CheckAndWarnPrintsMessageWhenUnstable) {
    StabilityAnalyzer analyzer(1.4, 0.0, 0.0);
    std::ostringstream out;
    EXPECT_FALSE(analyzer.checkAndWarn(out));
    EXPECT_NE(out.str().find("[WARNING]"), std::string::npos);
}

TEST(StabilityAnalyzerTest, CheckAndWarnSilentWhenStable) {
    StabilityAnalyzer analyzer(0.5, 0.1, 0.05);
    std::ostringstream out;
    EXPECT_TRUE(analyzer.checkAndWarn(out));
    EXPECT_TRUE(out.str().empty());
}

TEST(ModelSignalsTest, StepImpulseHarmonicValues) {
    DefaultSignalSource src;
    EXPECT_DOUBLE_EQ(src.getSignal(InputType::STEP, 0), 1.0);
    EXPECT_DOUBLE_EQ(src.getSignal(InputType::STEP, 10), 1.0);
    EXPECT_DOUBLE_EQ(src.getSignal(InputType::IMPULSE, 0), 0.0);
    EXPECT_DOUBLE_EQ(src.getSignal(InputType::IMPULSE, 1), 1.0);
    EXPECT_DOUBLE_EQ(src.getSignal(InputType::IMPULSE, 2), 0.0);
    EXPECT_NEAR(src.getSignal(InputType::HARMONIC, 3), std::sin(3.0), 1e-12);
}

TEST(ModelBaseTest, ResetRestoresInitialValue) {
    Model1_6 model(0.5, 0.2, 0.1, 1.0);
    model.simulate(5, InputType::STEP);
    model.reset(3.0);
    auto res = model.simulate(1, InputType::STEP);
    ASSERT_EQ(res.size(), 1u);
    EXPECT_DOUBLE_EQ(res[0], 3.0);
}

TEST(SignalSimulatorTest, ZeroOrNegativeStepsReturnsEmpty) {
    Model1_6 model(0.5, 0.1, 0.05, 1.0);
    DefaultSignalSource src;
    EXPECT_TRUE(SignalSimulator::run(model, 0, InputType::STEP, src).empty());
    EXPECT_TRUE(SignalSimulator::run(model, -3, InputType::STEP, src).empty());
}

TEST(Model1_6Test, ExactStepByStepCalculation) {
    Model1_6 model(0.5, 0.2, 0.1, 2.0);
    EXPECT_DOUBLE_EQ(model.calculateNext(1.0, 1), 2.0);
    EXPECT_DOUBLE_EQ(model.calculateNext(1.0, 2), 3.0);
    EXPECT_DOUBLE_EQ(model.calculateNext(1.0, 3), 3.9);
    EXPECT_DOUBLE_EQ(model.calculateNext(1.0, 4), 4.75);
}

TEST(Model2_10Test, ExactStepByStepCalculation) {
    Model2_10 model(0.5, 2.0);
    double y1 = 2.0 * std::tanh(1.0);
    EXPECT_NEAR(model.calculateNext(1.0, 1), y1, 1e-12);
    double y2 = 0.5 * y1 + 2.0 * std::tanh(0.5);
    EXPECT_NEAR(model.calculateNext(0.5, 2), y2, 1e-12);
}

TEST(Model3_4Test, ExactStepByStepCalculation) {
    Model3_4 model(0.2, 0.1);
    EXPECT_NEAR(model.calculateNext(1.0, 1), 1.0, 1e-12);
    EXPECT_NEAR(model.calculateNext(0.5, 2), 1.48, 1e-12);
}

TEST(Model3_4Test, SimulateWithHarmonicSignal) {
    Model3_4 model(0.1, 0.05);
    auto res = model.simulate(10, InputType::HARMONIC);
    ASSERT_EQ(res.size(), 10u);
    EXPECT_DOUBLE_EQ(res[0], 0.0);
}

struct Model1_6ConvergenceParam {
    double a1;
    double a2;
    double a3;
    double b;
    int steps;
    double expectedSteadyState;
};

class Model1_6ConvergenceTest : public ::testing::TestWithParam<Model1_6ConvergenceParam> {};

TEST_P(Model1_6ConvergenceTest, ConvergesToAnalyticalSteadyStateOnStepInput) {
    const auto& param = GetParam();
    StabilityAnalyzer analyzer(param.a1, param.a2, param.a3);
    ASSERT_TRUE(analyzer.isStable());

    Model1_6 model(param.a1, param.a2, param.a3, param.b);
    auto results = model.simulate(param.steps, InputType::STEP);
    ASSERT_EQ(results.size(), static_cast<size_t>(param.steps));
    EXPECT_NEAR(results.back(), param.expectedSteadyState, 1e-4);
}

INSTANTIATE_TEST_SUITE_P(
    LinearConvergenceCases,
    Model1_6ConvergenceTest,
    ::testing::Values(
        Model1_6ConvergenceParam{0.5, 0.0, 0.0, 1.0, 60, 2.0},
        Model1_6ConvergenceParam{0.4, 0.2, 0.1, 1.5, 80, 5.0},
        Model1_6ConvergenceParam{0.3, -0.1, 0.05, 1.5, 60, 2.0},
        Model1_6ConvergenceParam{0.6, -0.03, -0.01, 0.88, 80, 2.0},
        Model1_6ConvergenceParam{0.2, 0.2, 0.2, 2.0, 80, 5.0},
        Model1_6ConvergenceParam{0.1, 0.1, 0.1, 2.1, 60, 3.0}
    )
);

struct ImpulseDecayParam {
    int modelType;
    double p1;
    double p2;
    double p3;
    double p4;
};

class ImpulseDecayParameterizedTest : public ::testing::TestWithParam<ImpulseDecayParam> {};

TEST_P(ImpulseDecayParameterizedTest, DecaysTowardsZeroAfterImpulse) {
    const auto& p = GetParam();
    std::unique_ptr<Model> model;
    double tolerance = 1e-2;
    if (p.modelType == 1) {
        model = std::make_unique<Model1_6>(p.p1, p.p2, p.p3, p.p4);
    } else if (p.modelType == 2) {
        model = std::make_unique<Model2_10>(p.p1, p.p2);
    } else {
        model = std::make_unique<Model3_4>(p.p1, p.p2);
        tolerance = 0.25;
    }

    auto results = model->simulate(70, InputType::IMPULSE);
    ASSERT_EQ(results.size(), 70u);
    EXPECT_NEAR(results.back(), 0.0, tolerance);
}

INSTANTIATE_TEST_SUITE_P(
    AllModelsImpulseDecay,
    ImpulseDecayParameterizedTest,
    ::testing::Values(
        ImpulseDecayParam{1, 0.5, 0.1, 0.05, 1.0},
        ImpulseDecayParam{1, 0.3, 0.2, 0.1, 2.0},
        ImpulseDecayParam{2, 0.6, 1.5, 0.0, 0.0},
        ImpulseDecayParam{2, 0.4, 3.0, 0.0, 0.0},
        ImpulseDecayParam{3, 0.8, 0.2, 0.0, 0.0},
        ImpulseDecayParam{3, 0.5, 0.1, 0.0, 0.0}
    )
);

TEST(MockSignalControlTest, StepModeControlWithMock) {
    MockSignalSource mockSrc;
    EXPECT_CALL(mockSrc, getSignal(InputType::STEP, _))
        .Times(4)
        .WillRepeatedly(Return(2.0));

    Model1_6 model(0.5, 0.0, 0.0, 1.0);
    auto results = SignalSimulator::run(model, 5, InputType::STEP, mockSrc);

    ASSERT_EQ(results.size(), 5u);
    EXPECT_DOUBLE_EQ(results[0], 0.0);
    EXPECT_DOUBLE_EQ(results[1], 2.0);
    EXPECT_DOUBLE_EQ(results[2], 3.0);
    EXPECT_DOUBLE_EQ(results[3], 3.5);
    EXPECT_DOUBLE_EQ(results[4], 3.75);
}

TEST(MockSignalControlTest, ImpulseModeControlWithMock) {
    MockSignalSource mockSrc;
    EXPECT_CALL(mockSrc, getSignal(InputType::IMPULSE, 1)).WillOnce(Return(4.0));
    EXPECT_CALL(mockSrc, getSignal(InputType::IMPULSE, 2)).WillOnce(Return(0.0));
    EXPECT_CALL(mockSrc, getSignal(InputType::IMPULSE, 3)).WillOnce(Return(0.0));

    Model2_10 model(0.5, 1.0);
    auto results = SignalSimulator::run(model, 4, InputType::IMPULSE, mockSrc);

    ASSERT_EQ(results.size(), 4u);
    double y1 = std::tanh(4.0);
    EXPECT_NEAR(results[1], y1, 1e-12);
    EXPECT_NEAR(results[2], 0.5 * y1, 1e-12);
    EXPECT_NEAR(results[3], 0.25 * y1, 1e-12);
}

TEST(MockSignalControlTest, HarmonicModeControlWithMock) {
    MockSignalSource mockSrc;
    EXPECT_CALL(mockSrc, getSignal(InputType::HARMONIC, _))
        .Times(3)
        .WillRepeatedly(Invoke([](InputType, int step) {
            return std::cos(static_cast<double>(step));
        }));

    Model3_4 model(0.1, 0.1);
    auto results = SignalSimulator::run(model, 4, InputType::HARMONIC, mockSrc);

    ASSERT_EQ(results.size(), 4u);
    EXPECT_NEAR(results[1], std::cos(1.0), 1e-12);
}

TEST(MockSignalControlTest, ZeroInputSignalKeepsSystemAtRest) {
    MockSignalSource mockSrc;
    EXPECT_CALL(mockSrc, getSignal(_, _))
        .Times(5)
        .WillRepeatedly(Return(0.0));

    Model1_6 model(0.7, 0.2, 0.05, 3.0);
    auto results = SignalSimulator::run(model, 6, InputType::STEP, mockSrc);
    for (double val : results) {
        EXPECT_DOUBLE_EQ(val, 0.0);
    }
}

TEST(MockSignalControlTest, DefaultSignalSourceWorksThroughSimulator) {
    DefaultSignalSource defaultSrc;
    Model1_6 model(0.5, 0.0, 0.0, 1.0);
    auto results = SignalSimulator::run(model, 4, InputType::STEP, defaultSrc);
    ASSERT_EQ(results.size(), 4u);
    EXPECT_DOUBLE_EQ(results[1], 1.0);
    EXPECT_DOUBLE_EQ(results[2], 1.5);
    EXPECT_DOUBLE_EQ(results[3], 1.75);
}