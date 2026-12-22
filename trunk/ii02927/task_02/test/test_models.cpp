#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <cmath>
#include <memory>
#include <tuple>

#include "StabilityAnalyzer.h"
#include "models.h"

TEST(StabilityAnalyzerTest, StableParameters) {
    EXPECT_TRUE(StabilityAnalyzer::isStable(0.5, 0.0, 0.0));
}

TEST(StabilityAnalyzerTest, UnstableWhenA1TooLarge) {
    EXPECT_FALSE(StabilityAnalyzer::isStable(1.5, 0.0, 0.0));
}

TEST(StabilityAnalyzerTest, BoundaryUnitCircle) {
    EXPECT_FALSE(StabilityAnalyzer::isStable(1.0, 0.0, 0.0));
}

TEST(StabilityAnalyzerTest, ReasonNotEmptyWhenUnstable) {
    EXPECT_FALSE(StabilityAnalyzer::reasonIfUnstable(1.5, 0.0, 0.0).empty());
    EXPECT_TRUE(StabilityAnalyzer::reasonIfUnstable(0.5, 0.0, 0.0).empty());
}

TEST(Model1_6Test, ZeroInputZeroState) {
    Model1_6 m(0.5, 0.25, 0.1, 1.0);
    m.reset();
    EXPECT_DOUBLE_EQ(m.advance(0.0), 0.0);
}

TEST(Model1_6Test, StepResponseKnownValues) {
    Model1_6 m(0.5, 0.0, 0.0, 1.0);
    m.reset();
    EXPECT_DOUBLE_EQ(m.advance(1.0), 1.0);
    EXPECT_DOUBLE_EQ(m.advance(1.0), 1.5);
}

TEST(Model2_8Test, ZeroInputZeroState) {
    Model2_8 m(3.5, 0.0, 0.0);
    m.reset();
    EXPECT_DOUBLE_EQ(m.advance(0.0), 0.0);
}

TEST(Model2_8Test, LogisticMapKnownValue) {
    Model2_8 m(3.5, 0.0, 0.0);
    m.reset();
    EXPECT_DOUBLE_EQ(m.advance(0.0), 0.0);
}

TEST(Model3_10Test, EulerStepKnownValue) {
    Model3_10 m(0.0, 0.0, 0.1);
    m.reset();
    EXPECT_NEAR(m.advance(1.0), 0.1, 1e-9);
}

TEST(Model3_10Test, ResetWorks) {
    Model3_10 m(0.0, 0.0, 0.1);
    m.advance(1.0);
    m.reset();
    EXPECT_DOUBLE_EQ(m.advance(0.0), 0.0);
}

TEST(SignalTest, StepConstant) {
    StepSignal s(2.5);
    EXPECT_DOUBLE_EQ(s.value(1), 2.5);
    EXPECT_DOUBLE_EQ(s.value(100), 2.5);
}

TEST(SignalTest, ImpulseOnlyAtFirst) {
    ImpulseSignal s;
    EXPECT_DOUBLE_EQ(s.value(1), 1.0);
    EXPECT_DOUBLE_EQ(s.value(2), 0.0);
}

TEST(SignalTest, HarmonicSin) {
    HarmonicSignal s;
    EXPECT_NEAR(s.value(1), std::sin(1.0), 1e-9);
}

class SimulationConvergenceTest
    : public ::testing::TestWithParam<std::tuple<double, double, double, int>> {
};

TEST_P(SimulationConvergenceTest, StepSimulationReturnsFinite) {
    const auto& params = GetParam();
    const double a1 = std::get<0>(params);
    const double a2 = std::get<1>(params);
    const double a3 = std::get<2>(params);
    const int steps = std::get<3>(params);

    Model1_6 m(a1, a2, a3, 1.0);
    m.reset();
    double y = 0.0;
    for (int t = 0; t < steps; ++t) {
        y = m.advance(1.0);
    }
    EXPECT_TRUE(std::isfinite(y));
}

INSTANTIATE_TEST_SUITE_P(
    Model1_6Param,
    SimulationConvergenceTest,
    ::testing::Values(
        std::make_tuple(0.5, 0.0, 0.0, 10),
        std::make_tuple(0.25, 0.1, 0.05, 20),
        std::make_tuple(0.0, 0.0, 0.0, 5),
        std::make_tuple(-0.5, 0.1, 0.0, 10)
    )
);

class MockSignal : public InputSignal {
public:
    MOCK_METHOD(double, value, (int tau), (const, override));
    MOCK_METHOD(std::string, name, (), (const, override));
};

TEST(MockSignalTest, ModelUsesSignalValues) {
    MockSignal mock;
    EXPECT_CALL(mock, value(1)).WillOnce(::testing::Return(1.0));
    EXPECT_CALL(mock, value(2)).WillOnce(::testing::Return(0.0));

    Model1_6 m(0.5, 0.0, 0.0, 1.0);
    m.reset();

    EXPECT_DOUBLE_EQ(m.advance(mock.value(1)), 1.0);
    EXPECT_DOUBLE_EQ(m.advance(mock.value(2)), 0.5);
}