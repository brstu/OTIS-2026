#include "control.h"
#include <gtest/gtest.h>
#include <cmath>
#include <limits>
#include <stdexcept>

TEST(Pid, ThreeTermsAndMemory) {
    Controller pid({2, 1, 0.25}, 0.5, 10);
    EXPECT_DOUBLE_EQ(pid.update(1), 3);
    EXPECT_DOUBLE_EQ(pid.update(1), 3);
    EXPECT_DOUBLE_EQ(pid.update(0.5), 2);
}
TEST(Pid, SaturationAndRelease) {
    Controller pid({0, 1, 0}, 1, 10);
    EXPECT_DOUBLE_EQ(pid.update(15), 10);
    EXPECT_DOUBLE_EQ(pid.update(15), 10);
    EXPECT_DOUBLE_EQ(pid.update(-1), 9);
    EXPECT_DOUBLE_EQ(pid.update(-20), 0);
}
TEST(Pid, InvalidParameters) {
    EXPECT_THROW(Controller({1,1,1}, 0, 10), std::invalid_argument);
    EXPECT_THROW(Controller({1,1,1}, 1, -1), std::invalid_argument);
    Controller pid({1,1,1}, 1, 10);
    EXPECT_THROW(pid.update(std::numeric_limits<double>::infinity()), std::overflow_error);
    EXPECT_THROW(makePlant(4, 0.1), std::invalid_argument);
}
TEST(Plant, RejectsInvalidSamplingPeriods) {
    for (double dt : {0.0, -0.1, std::numeric_limits<double>::infinity(),
                      std::numeric_limits<double>::quiet_NaN()})
        EXPECT_THROW(makePlant(3, dt), std::invalid_argument);
}

struct FirstStep { int plant; double expected; };
class PlantTest : public testing::TestWithParam<FirstStep> {};
TEST_P(PlantTest, ClosesLoopAndResetsBetweenExperiments) {
    const auto [index, expected] = GetParam();
    auto plant = makePlant(index, 0.1);
    for (int repeat = 0; repeat < 2; ++repeat) {
        auto result = simulate(*plant, {1,0,0}, Mode::Fixed, 2, 3, 0.01, 0.1);
        ASSERT_EQ(result.samples.size(), 4u);
        EXPECT_EQ(result.stop, Stop::Horizon);
        EXPECT_DOUBLE_EQ(result.samples[1].applied, 2);
        EXPECT_DOUBLE_EQ(result.samples[1].temperature, expected);
        EXPECT_DOUBLE_EQ(result.samples[1].error, 2-expected);
        EXPECT_DOUBLE_EQ(result.samples[2].applied, 2-expected);
    }
}
INSTANTIATE_TEST_SUITE_P(Variant4, PlantTest, testing::Values(FirstStep{1,2}, FirstStep{2,2}, FirstStep{3,0.2}));
TEST(StopMode, InitialErrorOnBoundary) {
    auto plant = makePlant(3, 0.1);
    auto result = simulate(*plant, {1,0,0}, Mode::Tolerance, 0.1, 4, 0.1, 0.1);
    EXPECT_EQ(result.samples.size(), 1u);
    EXPECT_EQ(result.stop, Stop::Reached);
}
TEST(StopMode, HitOnFinalStep) {
    auto plant = makePlant(1, 0.1);
    EXPECT_EQ(simulate(*plant, {1,0,0}, Mode::Tolerance, 2, 1, 0.01, 0.1).stop, Stop::Reached);
}
TEST(StopMode, UnreachableTarget) {
    auto plant = makePlant(3, 0.1);
    auto result = simulate(*plant, {0,0,0}, Mode::Tolerance, 2, 5, 0.1, 0.1);
    EXPECT_EQ(result.stop, Stop::Limit);
    EXPECT_EQ(result.samples.size(), 6u);
}
TEST(StopMode, RegulatesTemperature) {
    auto plant = makePlant(3, 0.1);
    auto result = simulate(*plant, {1,0.8,0.05}, Mode::Tolerance, 2, 200, 0.02, 0.1);
    EXPECT_EQ(result.stop, Stop::Reached);
    ASSERT_EQ(result.samples.size(), 41u);
    EXPECT_GT(std::abs(result.samples[39].error), 0.02);
    EXPECT_LE(std::abs(result.samples.back().error), 0.02);
    EXPECT_DOUBLE_EQ(result.samples.back().time, 4.0);
}
TEST(StopMode, DivergingPlant) {
    auto plant = makePlant(2, 0.1);
    auto result = simulate(*plant, {1,0,0}, Mode::Fixed, 100, 50, 0.01, 0.1);
    EXPECT_EQ(result.stop, Stop::Diverged);
    EXPECT_LE(std::abs(result.samples.back().temperature), 1e6);
}
TEST(StopMode, InvalidRun) {
    auto plant = makePlant(3, 0.1);
    EXPECT_THROW(simulate(*plant, {1,1,1}, Mode::Fixed, 1, 0, 0.1, 0.1), std::invalid_argument);
    EXPECT_THROW(simulate(*plant, {1,1,1}, Mode::Tolerance, 1, 4, 0, 0.1), std::invalid_argument);
}
