#include "Simulation.h"
#include <gtest/gtest.h>
#include <array>
#include <cmath>
#include <stdexcept>

namespace otis14 {
namespace {
struct Steps {
    int signal;
    std::array<double, 4> expected;
};
class LinearSteps : public testing::TestWithParam<Steps> {};
TEST_P(LinearSteps, FourOutputs) {
    Model1_3 model(0.6, -0.15, 0.4);
    const auto& example = GetParam();
    const auto rows = simulate(model, 4, selectSignal(example.signal));
    for (std::size_t i = 0; i < rows.size(); ++i) {
        EXPECT_NEAR(rows[i].output, example.expected[i], 1e-12) << "k=" << i;
    }
}
INSTANTIATE_TEST_SUITE_P(Controls, LinearSteps, testing::Values(
    Steps{1, {0.4, 0.64, 0.724, 0.7384}},
    Steps{2, {0.4, 0.24, 0.084, 0.0144}},
    Steps{3, {0, 0.33658839392315865, 0.5656720070841679, 0.34536294838597376}}));

struct Limit {
    double a1, a2, b, target;
};
class LinearLimit : public testing::TestWithParam<Limit> {};
TEST_P(LinearLimit, ConstantInput) {
    const auto p = GetParam();
    Model1_3 model(p.a1, p.a2, p.b, 4);
    EXPECT_NEAR(simulate(model, 200, selectSignal(1)).back().output, p.target, 1e-10);
}
INSTANTIATE_TEST_SUITE_P(Stable, LinearLimit, testing::Values(
    Limit{0.6, -0.15, 0.4, 8.0/11}, Limit{0.5, 0.25, 1, 4},
    Limit{-0.5, 0, 3, 2}, Limit{0, -0.5, 0, 0}));

TEST(Linear, BothInitialStatesAreRestored) {
    Model1_3 m(0.5, 0.25, 1, 4);
    EXPECT_DOUBLE_EQ(m.computeStep(0), 3);
    EXPECT_DOUBLE_EQ(m.computeStep(0), 2.5);
    m.resetState();
    EXPECT_DOUBLE_EQ(m.value(), 4);
    EXPECT_DOUBLE_EQ(m.computeStep(0), 3);
}
TEST(Linear, ZeroAtRest) {
    Model1_3 m(0.6, -0.15, 0.4);
    EXPECT_DOUBLE_EQ(m.computeStep(0), 0);
    EXPECT_STREQ(m.getTitle(), "Model 1.3");
}

struct RelayCase {
    double u, y, sign;
};
class RelayStep : public testing::TestWithParam<RelayCase> {};
TEST_P(RelayStep, Hysteresis) {
    const auto p = GetParam();
    Model2_7 relay(0, 1, 0.2, p.y);
    EXPECT_DOUBLE_EQ(relay.computeStep(p.u), p.sign);
}
INSTANTIATE_TEST_SUITE_P(Thresholds, RelayStep, testing::Values(
    RelayCase{0.200001,-1,1}, RelayCase{-0.200001,1,-1},
    RelayCase{0.2,1,1}, RelayCase{0.2,-1,-1}, RelayCase{0.2,0,-1},
    RelayCase{-0.2,1,1}, RelayCase{-0.2,-1,-1}, RelayCase{-0.2,0,-1},
    RelayCase{0,0,-1}, RelayCase{-0.19,1,1}, RelayCase{0.19,-1,-1}));

TEST(Relay, InjectedSwitchSequence) {
    Model2_7 m(0.75, 0.5, 0.2);
    const std::array control{1., 0., -1., -1., 0.};
    const auto rows = simulate(m, 5, [&](int k) { return control.at(k); });
    const std::array expected{0.5, 0.875, 0.15625, -0.3828125, -0.787109375};
    for (std::size_t i = 0; i < rows.size(); ++i) {
        EXPECT_DOUBLE_EQ(rows[i].output, expected[i]);
    }
    m.resetState();
    EXPECT_DOUBLE_EQ(m.computeStep(0), -0.5);
    EXPECT_STREQ(m.getTitle(), "Model 2.7");
}
TEST(Relay, NegativeThreshold) {
    EXPECT_THROW(Model2_7(1, 1, -0.1), std::invalid_argument);
}
TEST(Relay, StepConverges) {
    Model2_7 m(0.75, 0.5, 0.2);
    EXPECT_NEAR(simulate(m, 120, selectSignal(1)).back().output, 2, 1e-12);
}

struct DecayCase {
    double a, dt, initial, expected;
};
class EulerStep : public testing::TestWithParam<DecayCase> {};
TEST_P(EulerStep, OneStepAndReset) {
    const auto p = GetParam();
    Model3_1 m(p.a, p.dt, p.initial);
    EXPECT_NEAR(m.computeStep(100), p.expected, 1e-12);
    m.resetState();
    EXPECT_NEAR(m.computeStep(-100), p.expected, 1e-12);
}
INSTANTIATE_TEST_SUITE_P(TimeSteps, EulerStep, testing::Values(
    DecayCase{0.15,0.5,10,9.25}, DecayCase{0,1,7,7}, DecayCase{1,1,5,0},
    DecayCase{1,2,5,-5}, DecayCase{1,0.1,0,0}, DecayCase{0.5,0.5,-4,-3}));

TEST(Euler, SmallerStepReducesErrorAtOneSecond) {
    const double exact = 10 * std::exp(-0.15);
    Model3_1 coarse(0.15, 0.5), fine(0.15, 0.01);
    const double y2 = simulate(coarse, 2, selectSignal(1)).back().output;
    const double y100 = simulate(fine, 100, selectSignal(3)).back().output;
    EXPECT_NEAR(y2, 8.55625, 1e-12);
    EXPECT_LT(std::abs(y100 - exact), std::abs(y2 - exact));
    EXPECT_NEAR(y100, exact, 0.001);
    EXPECT_STREQ(fine.getTitle(), "Model 3.1");
}
TEST(Euler, RejectNonPositiveStep) {
    EXPECT_THROW(Model3_1(1, 0), std::invalid_argument);
    EXPECT_THROW(Model3_1(1, -1), std::invalid_argument);
}
}
}
