#include "pid.hpp"
#include <gtest/gtest.h>
#include <limits>
#include <cmath>
#include <stdexcept>

TEST(PidTest, ComputesProportionalIntegralAndDerivativeTerms) {
    Pid pid({0.5, 0.5, 0.25});
    EXPECT_DOUBLE_EQ(pid.update(1.0, 0.5), 0.75);
    EXPECT_DOUBLE_EQ(pid.update(0.5, 0.5), 0.375);
}

TEST(PidTest, ClampsActuatorAndIntegral) {
    Pid pid({0.0, 1.0, 0.0});
    EXPECT_DOUBLE_EQ(pid.update(100.0, 1.0), 3.0);
    EXPECT_DOUBLE_EQ(pid.update(-9.0, 1.0), 1.0);
    EXPECT_DOUBLE_EQ(pid.update(-100.0, 1.0), 0.0);
}

TEST(PidTest, RejectsInvalidParameters) {
    EXPECT_THROW(Pid({-1.0, 0.0, 0.0}), std::invalid_argument);
    Pid pid({1.0, 0.0, 0.0});
    EXPECT_THROW(pid.update(1.0, 0.0), std::invalid_argument);
    EXPECT_THROW(pid.update(std::numeric_limits<double>::infinity(), 0.1), std::invalid_argument);
}

TEST(Regulation, FixedLengthIncludesInitialStateAndDelay) {
    DelayedLinearModel plant(0.7, 0.5, 2);
    const auto run = regulate(plant, {0.75, 0.6, 0.01}, {1.0, 0.1, 3, std::nullopt});
    ASSERT_EQ(run.samples.size(), 4u);
    EXPECT_DOUBLE_EQ(run.samples[0].output, 0.0);
    EXPECT_DOUBLE_EQ(run.samples[1].output, 0.0);
    EXPECT_DOUBLE_EQ(run.samples[2].output, 0.0);
    EXPECT_NEAR(run.samples[3].output, 0.405, 1e-12);
    EXPECT_DOUBLE_EQ(run.samples[3].openLoop, 0.5);
}

TEST(Regulation, DistinguishesInitialSuccessAndStepLimit) {
    DelayedLinearModel plant(0.7, 0.5, 2);
    const auto initial = regulate(plant, {0.0, 0.0, 0.0}, {0.0, 0.1, 4, 0.01});
    EXPECT_TRUE(initial.reachedTolerance);
    EXPECT_EQ(initial.samples.size(), 1u);
    const auto limited = regulate(plant, {0.0, 0.0, 0.0}, {1.0, 0.1, 4, 0.01});
    EXPECT_FALSE(limited.reachedTolerance);
    EXPECT_EQ(limited.samples.size(), 5u);
    EXPECT_THROW(regulate(plant, {1.0, 0.0, 0.0}, {1.0, 0.1, 0, 0.01}), std::invalid_argument);
}

class Convergence : public testing::TestWithParam<double> {};

TEST_P(Convergence, AllPlantsConvergeAndCanStopAtTolerance) {
    const double reference = GetParam();
    const auto verify = [reference](const Model& plant, Gains gains) {
        SCOPED_TRACE(plant.id());
        const auto fixed = regulate(plant, gains, {reference, 0.1, 200, std::nullopt});
        EXPECT_NEAR(fixed.samples.back().output, reference, 0.001);
        const auto adaptive = regulate(plant, gains, {reference, 0.1, 200, 0.01});
        ASSERT_TRUE(adaptive.reachedTolerance);
        ASSERT_GE(adaptive.samples.size(), 2u);
        EXPECT_LT(adaptive.samples.back().step, 200u);
        EXPECT_LE(std::abs(adaptive.samples.back().error), 0.01);
        EXPECT_GT(std::abs(adaptive.samples[adaptive.samples.size() - 2].error), 0.01);
    };
    verify(DelayedLinearModel(0.7, 0.5, 2), {0.75, 0.6, 0.01});
    verify(PolynomialNonlinearModel(0.25, 0.15, 0.6), {0.35, 0.4, 0.01});
    verify(OffsetEulerModel(0.7, 0.3), {0.9, 0.6, 0.02});
}

INSTANTIATE_TEST_SUITE_P(Targets, Convergence, testing::Values(0.6, 1.0));


TEST(Regulation, AppliesInitialOutputAndDelayedInputHistory) {
    DelayedLinearModel plant(0.7, 0.5, 2);
    const auto run = regulate(plant, {0.0, 0.0, 0.0},
                              {1.0, 0.1, 3, std::nullopt, 0.2, 0.15, 0.4, 2});
    ASSERT_EQ(run.samples.size(), 4u);
    EXPECT_DOUBLE_EQ(run.samples.front().output, 0.2);
    EXPECT_DOUBLE_EQ(run.samples.front().control, 0.4);
    EXPECT_NEAR(run.samples[1].output, 0.34, 1e-12);
    EXPECT_NEAR(run.samples[2].output, 0.438, 1e-12);
    EXPECT_NEAR(run.samples[3].output, 0.3066, 1e-12);
}