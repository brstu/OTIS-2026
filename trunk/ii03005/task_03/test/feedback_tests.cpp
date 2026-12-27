#include "Chart.h"
#include <gtest/gtest.h>
#include <limits>
#include <sstream>

namespace thermal {
namespace {
using Kind = DynamicModelKind;

TEST(PidLaw, IncludesCurrentIntegralAndSecondDifference) {
    IncrementalPid pid({2, 1, 0.5}, 0.5);
    EXPECT_DOUBLE_EQ(pid.command(4), 14);
    EXPECT_DOUBLE_EQ(pid.command(3), 8.5);
    EXPECT_DOUBLE_EQ(pid.command(3), 11);
}

TEST(PidLaw, SaturationDoesNotStoreExcess) {
    IncrementalPid pid({0, 1, 0}, 1);
    EXPECT_DOUBLE_EQ(pid.command(120), 100);
    EXPECT_DOUBLE_EQ(pid.command(-3), 97);
    EXPECT_DOUBLE_EQ(pid.command(-110), 0);
    EXPECT_DOUBLE_EQ(pid.command(1), 1);
}

TEST(PidLaw, RejectsInvalidNumbers) {
    const auto inf = std::numeric_limits<double>::infinity();
    EXPECT_THROW(IncrementalPid({}, 0), std::invalid_argument);
    EXPECT_THROW(IncrementalPid({1, inf, 0}, 1), std::invalid_argument);
    IncrementalPid pid({1, 0, 0}, 1);
    EXPECT_THROW(pid.command(inf), std::overflow_error);
}

TEST(Feedback, FixedLengthIncludesInitialReading) {
    auto plant = makePlant(Kind::Linear18, 0);
    const auto rows = simulate(plant, plant.tuning, {60, 30, std::nullopt});
    ASSERT_EQ(rows.size(), 31u);
    EXPECT_DOUBLE_EQ(rows.front().temperature, 0);
    EXPECT_NEAR(rows[1].power, 93.0, 1e-10);
    EXPECT_NEAR(rows[1].temperature, 37.2, 1e-10);
    EXPECT_NEAR(rows[1].error, 22.8, 1e-10);
    EXPECT_NEAR(rows[2].temperature, 50.436, 1e-10);
}

TEST(Feedback, InitialErrorOnBoundaryRequiresNoHeating) {
    auto plant = makePlant(Kind::DeadZone23, 41);
    EXPECT_EQ(simulate(plant, plant.tuning, {40, 100, 1.0}).size(), 1u);
}

TEST(Feedback, StopsAtFirstEntryFromAbove) {
    auto plant = makePlant(Kind::DeadZone23, 50);
    const auto rows = simulate(plant, {}, {18, 50, 0.01});
    ASSERT_EQ(rows.size(), 3u);
    EXPECT_DOUBLE_EQ(rows.back().temperature, 18);
}

TEST(Feedback, UnreachableTargetStopsAtLimit) {
    auto plant = makePlant(Kind::Euler33, 0);
    const auto rows = simulate(plant, plant.tuning, {200, 150, 0.1});
    ASSERT_EQ(rows.size(), 151u);
    EXPECT_GT(rows.back().error, 39.99);
}

TEST(Feedback, InvalidExperiment) {
    auto plant = makePlant(Kind::Euler33, 0);
    EXPECT_THROW(simulate(plant, {}, {30, 0, {}}), std::invalid_argument);
    EXPECT_THROW(simulate(plant, {}, {30, 10, -1.0}), std::invalid_argument);
}

class TemperatureLoop : public testing::TestWithParam<Kind> {};

TEST_P(TemperatureLoop, ReachesToleranceAtTwoSetpoints) {
    for (double target : {40.0, 80.0}) {
        auto plant = makePlant(GetParam(), 0);
        EXPECT_TRUE(plant.stability.asymptotically_stable);
        const auto rows = simulate(plant, plant.tuning, {target, 200, 0.1});
        ASSERT_GT(rows.size(), 1u);
        EXPECT_LE(std::abs(rows.back().error), 0.1);
        EXPECT_GT(std::abs(rows[rows.size()-2].error), 0.1);
        for (const auto& row : rows) {
            EXPECT_GE(row.power, 0);
            EXPECT_LE(row.power, 100);
            EXPECT_DOUBLE_EQ(row.error, target - row.temperature);
        }
    }
}

INSTANTIATE_TEST_SUITE_P(Variant24, TemperatureLoop,
    testing::Values(Kind::Linear18, Kind::DeadZone23, Kind::Euler33));

TEST(Plot, IncludesBothSeriesEvenAtStart) {
    auto plant = makePlant(Kind::Linear18, 20);
    std::ostringstream out;
    drawChart(out, plant, 20, simulate(plant, plant.tuning, {20, 5, 0.1}));
    const auto svg = out.str();
    EXPECT_NE(svg.find("Температура y"), std::string::npos);
    EXPECT_NE(svg.find("воздействие u"), std::string::npos);
    EXPECT_EQ(svg.find("nan"), std::string::npos);
    EXPECT_EQ(svg.find("inf"), std::string::npos);
}
} // namespace
} // namespace thermal
