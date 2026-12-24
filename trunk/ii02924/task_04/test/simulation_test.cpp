#include "simulation.hpp"

#include <gtest/gtest.h>
#include <stdexcept>
#include <tuple>

TEST(Plant, FirstTwoStepsMatchHandCalculation) {
    LinearPlant plant;
    EXPECT_DOUBLE_EQ(plant.update(1.0), 0.4);
    EXPECT_DOUBLE_EQ(plant.update(1.0), 0.6);
}

TEST(Controller, SameProportionalGainAndControlLimitsAsLab3) {
    PIDController p({"P", 0.8, 0.0, 0.0});
    EXPECT_DOUBLE_EQ(p.update(0.5), 0.4);
    EXPECT_DOUBLE_EQ(p.update(10.0), 5.0);
    EXPECT_DOUBLE_EQ(p.update(-10.0), -5.0);
}

class CoolingAtStep : public testing::TestWithParam<std::tuple<Cooling, int, double>> {};

TEST_P(CoolingAtStep, AppliesOnlyInsideTheCoolingInterval) {
    const auto [mode, step, expected] = GetParam();
    const Experiment experiment{mode, 1.0, 0.3, 10, 4, 25};
    EXPECT_DOUBLE_EQ(experiment.disturbanceAt(step), expected);
}

INSTANTIATE_TEST_SUITE_P(IntervalBoundaries, CoolingAtStep, testing::Values(
    std::make_tuple(Cooling::temporary, 9, 0.0),
    std::make_tuple(Cooling::temporary, 10, 0.3),
    std::make_tuple(Cooling::temporary, 13, 0.3),
    std::make_tuple(Cooling::temporary, 14, 0.0),
    std::make_tuple(Cooling::permanent, 24, 0.3)
));

TEST(Experiment, RejectsInvalidParameters) {
    EXPECT_THROW(compareControllers({Cooling::temporary, 1.0, 0.3, 10, 10, 20}),
                 std::invalid_argument);
    EXPECT_THROW(compareControllers({Cooling::permanent, 1.0, 0.3, 0, 0, 20}),
                 std::invalid_argument);
}

TEST(Experiment, DisturbanceLowersTheFirstAffectedOutputByPointTwelve) {
    const auto calm = compareControllers({Cooling::temporary, 1.0, 0.0, 10, 4, 25});
    const auto cooling = compareControllers({Cooling::temporary, 1.0, 0.3, 10, 4, 25});
    ASSERT_EQ(cooling.size(), 3U);
    for (std::size_t i = 0; i < cooling.size(); ++i) {
        EXPECT_NEAR(cooling[i].samples[9].temperature, calm[i].samples[9].temperature, 1e-12);
        EXPECT_NEAR(cooling[i].samples[10].temperature, calm[i].samples[10].temperature - 0.12, 1e-12);
    }
}

TEST(Metrics, CountsFiveConsecutiveStepsAndResetsAfterLeavingTolerance) {
    const Experiment experiment{Cooling::temporary, 1.0, 0.3, 5, 2, 20};
    std::vector<Sample> samples(20, {0.6, 0.0});
    samples[5].temperature = 0.3;
    samples[9].temperature = 0.58;

    const auto metrics = measure(experiment, samples);
    EXPECT_DOUBLE_EQ(metrics.baseline, 0.6);
    EXPECT_DOUBLE_EQ(metrics.maximumDrop, 0.3);
    ASSERT_TRUE(metrics.recoverySteps);
    EXPECT_EQ(*metrics.recoverySteps, 8);
    EXPECT_NEAR(metrics.finalError, (12 * 0.4 + 0.42) / 13, 1e-12);
}

TEST(Metrics, RetainsMissingRecoveryWhenTheSimulationEndsTooSoon) {
    const Experiment experiment{Cooling::temporary, 1.0, 0.3, 12, 4, 20};
    const std::vector<Sample> samples(20, {0.6, 0.0});
    EXPECT_FALSE(measure(experiment, samples).recoverySteps);
}

TEST(Metrics, PermanentCoolingAveragesAbsoluteErrorWithoutReportingRecovery) {
    const Experiment experiment{Cooling::permanent, 1.0, 0.3, 10, 0, 32};
    std::vector<Sample> samples(32, {0.75, 0.0});
    samples[31].temperature = 1.25;

    const auto metrics = measure(experiment, samples);
    EXPECT_DOUBLE_EQ(metrics.finalError, 0.25);
    EXPECT_FALSE(metrics.recoverySteps);
}

TEST(Experiment, PermanentCoolingShowsSmallerFinalErrorWithIntegralAction) {
    const auto runs = compareControllers({Cooling::permanent, 1.0, 0.3, 160, 0, 350});
    ASSERT_EQ(runs.size(), 3U);
    EXPECT_NEAR(runs[0].metrics.finalError, 0.615384615, 1e-6);
    EXPECT_LT(runs[1].metrics.finalError, 0.01);
    EXPECT_LT(runs[2].metrics.finalError, 0.01);
}
