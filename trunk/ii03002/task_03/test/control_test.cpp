/** @file control_test.cpp
 *  @brief Проверки расчёта, режимов остановки и интеграции с моделями.
 */
#include "Control.h"
#include <gtest/gtest.h>
#include <algorithm>
#include <cmath>
#include <limits>
#include <sstream>

namespace {
using namespace pid;

TEST(ControllerTest, UsesTwoPreviousErrors) {
    Controller c({1, 2, 0.01});
    EXPECT_NEAR(c.update(0.5), 0.65, 1e-12);
    EXPECT_NEAR(c.update(0.3), 0.44, 1e-12);
    EXPECT_NEAR(c.update(0.3), 0.52, 1e-12);
}

TEST(ControllerTest, IntegratorReleasesAfterSaturation) {
    Controller c({0, 10, 0});
    for (int i = 0; i < 50; ++i) {
        EXPECT_DOUBLE_EQ(c.update(3), 2);
    }
    EXPECT_DOUBLE_EQ(c.update(-0.5), 1.5);
    EXPECT_DOUBLE_EQ(c.update(-3), 0);
}

TEST(ControllerTest, InvalidGains) {
    EXPECT_THROW(Controller({-1, 0, 0}), std::invalid_argument);
    EXPECT_THROW(Controller({1, std::numeric_limits<double>::infinity(), 0}), std::invalid_argument);
}

TEST(SimulationTest, InitialStateAndFirstStep) {
    const auto r = simulate({Plant::linear, {1, 0, 0}, 40, 1, {}});
    ASSERT_EQ(r.samples.size(), 2u);
    EXPECT_DOUBLE_EQ(r.samples[0].temperature, 0);
    EXPECT_DOUBLE_EQ(r.samples[1].command, 0.4);
    EXPECT_DOUBLE_EQ(r.samples[1].temperature, 20);
}

TEST(SimulationTest, ShortVisitDoesNotStopRun) {
    const auto p = Plant::linear;
    const auto r = simulate({p, preset(p), 80, 100, 0.5});
    ASSERT_TRUE(r.settled);
    EXPECT_GT(r.samples.back().k, 20);
    ASSERT_GE(r.samples.size(), static_cast<size_t>(hold + 1));
    for (auto it = r.samples.end() - hold; it != r.samples.end(); ++it) {
        EXPECT_LE(std::abs(it->temperature - 80), 0.5);
    }
    EXPECT_GT(std::abs((r.samples.end() - hold - 1)->temperature - 80), 0.5);
}

TEST(SimulationTest, ReportsStepLimit) {
    const auto r = simulate({Plant::nonlinear, {0, 0, 0}, 60, 12, 1.0});
    EXPECT_FALSE(r.settled);
    EXPECT_EQ(r.samples.back().k, 12);
}

TEST(SimulationTest, RejectsInvalidSettings) {
    const auto p = Plant::linear;
    EXPECT_THROW(simulate({p, preset(p), 60, 0, {}}), std::invalid_argument);
    EXPECT_THROW(simulate({p, preset(p), 60, 10, -1}), std::invalid_argument);
    EXPECT_THROW(simulate({p, preset(p), 101, 10, {}}), std::invalid_argument);
    EXPECT_THROW(makePlant(static_cast<Plant>(4)), std::invalid_argument);
}

TEST(SimulationTest, CsvContainsInitialAndFinalState) {
    const Experiment e{Plant::differential, {1, 0, 0}, 50, 1, {}};
    std::ostringstream csv;
    writeCsv(csv, e, simulate(e));
    const auto text = csv.str();
    EXPECT_EQ(std::count(text.begin(), text.end(), '\n'), 3);
    EXPECT_NE(text.find("1,0.1,3.3,50,4,46,0.5,"), std::string::npos);
}

TEST(SimulationTest, ConsoleTableIncludesEverySampleAndRestoresPrecision) {
    const Experiment e{Plant::linear, {1, 0, 0}, 40, 1, {}};
    std::ostringstream console;
    writeTable(console, e, simulate(e));
    const auto text = console.str();
    EXPECT_EQ(std::count(text.begin(), text.end(), '\n'), 6);
    EXPECT_NE(text.find("|      0 |       0.0 |"), std::string::npos);
    EXPECT_NE(text.find("|      1 |       0.1 |    40.0000 |      20.0000 |     20.0000 |     0.40000 |"),
              std::string::npos);
    EXPECT_EQ(console.precision(), 6);
}

class PlantTest : public testing::TestWithParam<Plant> {};

TEST_P(PlantTest, FixedStepsAndTolerance) {
    const auto p = GetParam();
    for (double target : {40.0, 80.0, 100.0}) {
        const auto a = simulate({p, preset(p), target, 120, {}});
        EXPECT_EQ(a.samples.size(), 121u);
        EXPECT_NEAR(a.samples.back().temperature, target, 0.1);
        const auto b = simulate({p, preset(p), target, 120, 0.5});
        ASSERT_TRUE(b.settled);
        EXPECT_LT(b.samples.size(), a.samples.size());
        EXPECT_DOUBLE_EQ(b.samples.back().temperature, a.samples[b.samples.back().k].temperature);
    }
}

INSTANTIATE_TEST_SUITE_P(Variant9, PlantTest,
    testing::Values(Plant::linear, Plant::nonlinear, Plant::differential));
} // namespace
