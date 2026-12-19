#include "Control.h"
#include <gtest/gtest.h>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace pid14 {
namespace {
TEST(Pid, ProportionalOnly) {
    Controller c({2,0,0}, 1);
    EXPECT_DOUBLE_EQ(c.update(4), 8);
    EXPECT_DOUBLE_EQ(c.update(-3), -6);
}
TEST(Pid, IntegralWithHalfStep) {
    Controller c({0,3,0}, 0.5);
    EXPECT_DOUBLE_EQ(c.update(4), 6);
    EXPECT_DOUBLE_EQ(c.update(4), 12);
    EXPECT_DOUBLE_EQ(c.update(-2), 9);
}
TEST(Pid, DerivativeWithHistory) {
    Controller c({0,0,1}, 0.5);
    EXPECT_DOUBLE_EQ(c.update(3), 6);
    EXPECT_DOUBLE_EQ(c.update(1), -4);
    EXPECT_DOUBLE_EQ(c.update(1), 0);
}
TEST(Pid, SaturationAndReversal) {
    Controller c({0,1,0}, 1);
    EXPECT_DOUBLE_EQ(c.update(200), 100);
    EXPECT_DOUBLE_EQ(c.update(-1), 99);
    EXPECT_DOUBLE_EQ(c.update(-500), -100);
    EXPECT_DOUBLE_EQ(c.update(1), -99);
}
TEST(Pid, RejectsInvalidParameters) {
    EXPECT_THROW(Controller(Gains{}, 0), std::invalid_argument);
    EXPECT_THROW(Controller(Gains{}, -1), std::invalid_argument);
    Gains invalid;
    invalid.kd = std::numeric_limits<double>::infinity();
    EXPECT_THROW(Controller(invalid, 1), std::invalid_argument);
}
TEST(Pid, OverflowIsReported) {
    Controller c({3,0,0}, 1);
    EXPECT_THROW(c.update(std::numeric_limits<double>::max()), std::overflow_error);
}
TEST(Loop, ReferenceSteps) {
    const auto r = simulate(Experiment{});
    ASSERT_EQ(r.rows.size(), 30u);
    EXPECT_NEAR(r.rows[0].u, 44, 1e-12);
    EXPECT_NEAR(r.rows[0].after, 17.6, 1e-12);
    EXPECT_NEAR(r.rows[1].error, 2.4, 1e-12);
    EXPECT_NEAR(r.rows[1].u, 21.28, 1e-12);
    EXPECT_NEAR(r.rows[1].after, 19.072, 1e-12);
    EXPECT_NEAR(r.rows[2].after, 18.38784, 1e-12);
    EXPECT_NEAR(r.rows[2].open, 14.48, 1e-12);
}
TEST(Loop, NoFeedbackOutputWithZeroGains) {
    Experiment c;
    c.gains = {0,0,0};
    auto r = simulate(c);
    EXPECT_DOUBLE_EQ(r.finalValue(), 0);
    EXPECT_NEAR(r.rows[0].open, 8, 1e-12);
}
TEST(Loop, FixedCountEvenAtTarget) {
    Experiment c;
    c.target = 0;
    c.steps = 7;
    const auto r = simulate(c);
    EXPECT_EQ(r.stop, Stop::completed);
    EXPECT_EQ(r.rows.size(), 7u);
}
TEST(Loop, ToleranceIncludesEquality) {
    Experiment c;
    c.mode = Mode::tolerance;
    c.target = 0.1;
    const auto r = simulate(c);
    EXPECT_EQ(r.stop, Stop::reached);
    EXPECT_TRUE(r.rows.empty());
    EXPECT_EQ(r.finalValue(), 0);
}
struct StopCase {
    Kind plant;
    double target, epsilon;
    int maximum, count;
    Stop reason;
};
class ToleranceRun : public testing::TestWithParam<StopCase> {};
TEST_P(ToleranceRun, FirstEntryOrLimit) {
    const auto p = GetParam();
    Experiment c{p.plant, Mode::tolerance, p.target, p.maximum, p.epsilon, {}};
    const auto r = simulate(c);
    EXPECT_EQ(r.stop, p.reason);
    ASSERT_EQ(r.rows.size(), static_cast<std::size_t>(p.count));
    for (const auto& s : r.rows) {
        EXPECT_GT(std::abs(s.error), p.epsilon);
        EXPECT_LE(std::abs(s.u), 100);
    }
    EXPECT_EQ(std::abs(p.target - r.finalValue()) <= p.epsilon, p.reason == Stop::reached);
}
INSTANTIATE_TEST_SUITE_P(ModeB, ToleranceRun, testing::Values(
    StopCase{Kind::linear,20,0.1,100,9,Stop::reached},
    StopCase{Kind::linear,20,0.1,9,9,Stop::reached},
    StopCase{Kind::linear,20,0.1,8,8,Stop::exhausted},
    StopCase{Kind::linear,40,0.1,30,10,Stop::reached},
    StopCase{Kind::linear,-20,0.1,30,9,Stop::reached},
    StopCase{Kind::linear,120,0.1,50,50,Stop::exhausted},
    StopCase{Kind::relay,2,0.1,40,11,Stop::reached},
    StopCase{Kind::relay,20,0.1,40,40,Stop::exhausted},
    StopCase{Kind::decay,0,0.1,100,60,Stop::reached},
    StopCase{Kind::decay,20,0.1,40,40,Stop::exhausted},
    StopCase{Kind::decay,10,0.1,15,0,Stop::reached}));

TEST(Loop, InitialStateRestoredBetweenRuns) {
    Experiment c;
    simulate(c);
    EXPECT_DOUBLE_EQ(simulate(c).rows.front().u, 44);
}
TEST(Loop, DecayCoincidesWithUncontrolledCurve) {
    Experiment c;
    c.kind = Kind::decay;
    const auto result = simulate(c);
    for (const auto& row : result.rows) {
        EXPECT_DOUBLE_EQ(row.after, row.open);
    }
}
TEST(Loop, InvalidInput) {
    Experiment c;
    c.steps = 0;
    EXPECT_THROW(simulate(c), std::invalid_argument);
    c.steps = 100001;
    EXPECT_THROW(simulate(c), std::invalid_argument);
    c.steps = 20;
    c.mode = Mode::tolerance;
    c.epsilon = 0;
    EXPECT_THROW(simulate(c), std::invalid_argument);
    c.epsilon = -1;
    EXPECT_THROW(simulate(c), std::invalid_argument);
    c.epsilon = 0.1;
    c.target = std::numeric_limits<double>::quiet_NaN();
    EXPECT_THROW(simulate(c), std::invalid_argument);
}
}
}
