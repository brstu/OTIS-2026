#include "Plant.h"
#include <gtest/gtest.h>
#include <array>
#include <cmath>
#include <stdexcept>

namespace pid14 {
namespace {
struct Case { Kind kind; double start, period; const char* title; };
class PlantSetup : public testing::TestWithParam<Case> {};
TEST_P(PlantSetup, LabOneDefaults) {
    const auto p = GetParam();
    EXPECT_DOUBLE_EQ(makePlant(p.kind)->value(), p.start);
    EXPECT_DOUBLE_EQ(period(p.kind), p.period);
    EXPECT_STREQ(label(p.kind), p.title);
}
INSTANTIATE_TEST_SUITE_P(Models, PlantSetup, testing::Values(
    Case{Kind::linear,0,1,"1.3"}, Case{Kind::relay,0,1,"2.7"}, Case{Kind::decay,10,0.5,"3.1"}));

TEST(Plants, UnknownModel) {
    EXPECT_THROW(makePlant(static_cast<Kind>(0)), std::invalid_argument);
    EXPECT_THROW(label(static_cast<Kind>(0)), std::invalid_argument);
}
TEST(Plants, LinearStepHistory) {
    Linear plant;
    for (const double y : {0.4, 0.64, 0.724, 0.7384}) {
        EXPECT_NEAR(plant.step(1), y, 1e-12);
    }
}
TEST(Plants, LinearImpulse) {
    Linear plant;
    EXPECT_NEAR(plant.step(1), 0.4, 1e-12);
    EXPECT_NEAR(plant.step(0), 0.24, 1e-12);
    EXPECT_NEAR(plant.step(0), 0.084, 1e-12);
}
struct Switch { double first, second, expected; };
class RelayBand : public testing::TestWithParam<Switch> {};
TEST_P(RelayBand, Direction) {
    Relay plant;
    const auto c = GetParam();
    plant.step(c.first);
    EXPECT_DOUBLE_EQ(plant.step(c.second), c.expected);
}
INSTANTIATE_TEST_SUITE_P(Hysteresis, RelayBand, testing::Values(
    Switch{1,-0.2,0.875}, Switch{1,0.2,0.875}, Switch{1,-0.201,-0.125},
    Switch{-1,0.2,-0.875}, Switch{-1,-0.2,-0.875}, Switch{-1,0.201,0.125}));
TEST(Plants, RelayAtZero) {
    Relay plant;
    EXPECT_DOUBLE_EQ(plant.step(0), -0.5);
}
TEST(Plants, DecayIsIndependentOfInput) {
    Decay a, b;
    for (int n = 1; n <= 20; ++n) {
        EXPECT_DOUBLE_EQ(a.step(100), b.step(-100));
        EXPECT_NEAR(a.value(), 10 * std::pow(0.925, n), 1e-12);
    }
}
}
}
