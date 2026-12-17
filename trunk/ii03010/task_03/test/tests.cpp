#include "control.hpp"
#include "plot.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

using namespace otis3;

TEST(PidTest, UsesInitialControlAndBothErrors) {
    Pid pid({2, 1, 1}, 1, {-40, 40}, {5, 3, 1});
    EXPECT_DOUBLE_EQ(pid.update(4), 10);
    EXPECT_DOUBLE_EQ(pid.update(4), 13);
    EXPECT_THROW(Pid({1, 0, 0}, 1, {-2, 2}, {3, 0, 0}), std::invalid_argument);
}

TEST(Transition, BothCurvesStartWithSameDelayedInput) {
    otis::DelayedInputModel plant(0, 1, 2);
    const Settings settings{10, 0, 1, 3, std::nullopt};
    const Pid pid({1, 0, 0}, 1, {-40, 40}, {5, 0, 0});
    const auto trace = simulate(plant, pid, settings, {5, 5});
    EXPECT_EQ(trace.output, (std::vector<double>{0, 5, 5, 15}));
    EXPECT_EQ(simulateOpenLoop(plant, 0, 7, 3, {5, 5}), (std::vector<double>{0, 5, 5, 7}));
}

TEST(PidTest, MatchesThreeIncrementalStepsCalculatedByHand) {
    Pid pid({2, 1, 0.5}, 0.5, {-100, 100});
    EXPECT_DOUBLE_EQ(pid.update(2), 7);
    EXPECT_DOUBLE_EQ(pid.update(1), 2.5);
    EXPECT_DOUBLE_EQ(pid.update(1), 4);
}

TEST(PidTest, UsesTheAppliedValueForTheNextIncrement) {
    Pid pid({0, 1, 0}, 1, {-1, 1});
    EXPECT_DOUBLE_EQ(pid.update(10), 1);
    EXPECT_DOUBLE_EQ(pid.update(0), 1);
    EXPECT_DOUBLE_EQ(pid.update(-0.5), 0.5);
    EXPECT_DOUBLE_EQ(pid.update(-5), -1);
    EXPECT_DOUBLE_EQ(pid.update(0.25), -0.75);
}

TEST(PidTest, RejectsInvalidConfigurationAndInvalidError) {
    const double infinity = std::numeric_limits<double>::infinity();
    EXPECT_THROW(Pid({1, 1, 1}, 0, {-1, 1}), std::invalid_argument);
    EXPECT_THROW(Pid({1, 1, 1}, 1, {1, 1}), std::invalid_argument);
    EXPECT_THROW(Pid({infinity, 1, 1}, 1, {-1, 1}), std::invalid_argument);
    Pid valid({1, 0, 0}, 1, {-10, 10});
    EXPECT_THROW(valid.update(infinity), std::overflow_error);
    EXPECT_DOUBLE_EQ(valid.update(1), 1);
}

TEST(ClosedLoop, FixedModeKeepsEveryStepAndRespectsInputDelay) {
    const otis::DelayedInputModel plant(0.5, 1, 2);
    const auto trace = simulate(plant, Pid({1, 0, 0}, 1, {-10, 10}), {1, 0, 1, 5, std::nullopt});
    EXPECT_EQ(trace.reason, StopReason::fixedSteps);
    EXPECT_EQ(trace.output, (std::vector<double>{0, 0, 0, 1, 1.5, 1.75}));
    EXPECT_EQ(trace.control, (std::vector<double>{1, 1, 1, 0, -0.5}));
}

TEST(ClosedLoop, UsesTheRelayPlantInTheFeedbackLoop) {
    const otis::RelayModel plant(0.5, 1, 0.25);
    const auto trace = simulate(plant, Pid({1, 0, 0}, 1, {-10, 10}), {2, 0, 1, 3, std::nullopt});
    EXPECT_EQ(trace.output, (std::vector<double>{0, 1, 1.5, 1.75}));
    EXPECT_EQ(trace.control, (std::vector<double>{2, 1, 0.5}));
}

TEST(ClosedLoop, FeedsTheComputedControlToTheEulerPlant) {
    constexpr double halfPi = 1.57079632679489661923;
    const otis::DifferentialModel plant(2, 0.25);
    const auto trace = simulate(plant, Pid({1, 0, 0}, 0.25, {-10, 10}),
                                {halfPi, 0, 0.25, 2, std::nullopt});
    ASSERT_EQ(trace.output.size(), 3);
    EXPECT_NEAR(trace.output[1], 0.5, 1e-12);
    EXPECT_NEAR(trace.output[2], 0.5 + 0.5 * std::cos(0.5), 1e-12);
    ASSERT_EQ(trace.control.size(), 2);
    EXPECT_NEAR(trace.control[1], halfPi - 0.5, 1e-12);
}

TEST(Stopping, ChecksInitialStateAndInclusiveTolerance) {
    const otis::DelayedInputModel plant(0.5, 1, 2);
    const auto trace = simulate(plant, Pid({1, 0, 0}, 1, {-10, 10}), {1, 0.875, 1, 5, 0.125});
    EXPECT_EQ(trace.reason, StopReason::toleranceReached);
    EXPECT_EQ(trace.output, std::vector<double>{0.875});
    EXPECT_TRUE(trace.control.empty());
}

TEST(Stopping, StopsOnFirstEntryEvenWhenItOccursAtTheStepLimit) {
    const otis::DelayedInputModel plant(0.5, 1, 2);
    for (const std::size_t limit : {3, 10}) {
        const auto trace = simulate(plant, Pid({1, 0, 0}, 1, {-10, 10}), {1, 0, 1, limit, 0.01});
        EXPECT_EQ(trace.reason, StopReason::toleranceReached);
        EXPECT_EQ(trace.output, (std::vector<double>{0, 0, 0, 1}));
    }
}

TEST(Stopping, ReportsUnreachedToleranceAtTheLimit) {
    const otis::DelayedInputModel plant(0.5, 1, 2);
    const auto trace = simulate(plant, Pid({0, 0, 0}, 1, {-10, 10}), {1, 0, 1, 4, 0.01});
    EXPECT_EQ(trace.reason, StopReason::stepLimit);
    EXPECT_EQ(trace.control.size(), 4);
    EXPECT_DOUBLE_EQ(trace.output.back(), 0);
}

TEST(Stopping, RejectsInvalidToleranceAndStepCount) {
    const otis::DelayedInputModel plant(0.5, 1, 2);
    const Pid pid({1, 0, 0}, 1, {-10, 10});
    EXPECT_THROW(simulate(plant, pid, {1, 0, 1, 4, -0.01}), std::invalid_argument);
    EXPECT_THROW(simulate(plant, pid, {1, 0, 1, 0, std::nullopt}), std::invalid_argument);
}

TEST(Transition, DistinguishesFirstCrossingFromStayingInTheBand) {
    const Trace trace{{0, 2, 3, 2.125, 2}, {}, StopReason::fixedSteps};
    const auto result = measure(trace, 2, 0.125);
    EXPECT_DOUBLE_EQ(result.finalError, 0);
    EXPECT_DOUBLE_EQ(result.overshoot, 1);
    EXPECT_EQ(result.firstInBand, 1);
    EXPECT_EQ(result.stayedInBandFrom, 3);
}

TEST(Transition, BaselineUsesTheSameInitialStateAndPlantDelay) {
    const otis::DelayedInputModel plant(0.5, 1, 2);
    EXPECT_EQ(simulateOpenLoop(plant, 0, 2, 4), (std::vector<double>{0, 0, 0, 2, 3}));
    EXPECT_EQ(simulateOpenLoop(plant, 1, 2, 0), std::vector<double>{1});
}

TEST(Plot, IncludesAllSeriesAndHandlesAnInitialHit) {
    const Settings settings{1, 0, 1, 2, std::nullopt};
    std::ostringstream svg;
    writePlot(svg, "P & I", settings, {{0, 1, 1}, {1, 0}, StopReason::fixedSteps}, {0, 0, 0});
    const auto text = svg.str();
    EXPECT_NE(text.find("P &amp; I"), std::string::npos);
    EXPECT_NE(text.find(R"(<polyline fill="none" stroke="#1769aa")"), std::string::npos);
    EXPECT_NE(text.find(R"(<polyline fill="none" stroke="#218343")"), std::string::npos);
    EXPECT_NE(text.find(R"(<path fill="none" stroke="#c93134")"), std::string::npos);
    EXPECT_NE(text.find("Target g = 1"), std::string::npos);

    std::ostringstream initial;
    writePlot(initial, "Initial hit", {1, 1, 1, 2, 0.1},
              {{1}, {}, StopReason::toleranceReached}, {1});
    EXPECT_NE(initial.str().find("<circle"), std::string::npos);
    EXPECT_EQ(initial.str().find("nan"), std::string::npos);
}

} // namespace
