#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <cmath>
#include "models.h"
#include "PIDController.h"
#include "Simulation.h"

TEST(PIDControllerTest, ZeroErrorNoOutput) {
    PIDController pid(1.0, 0.1, 0.01, 0.1);
    pid.reset();
    EXPECT_DOUBLE_EQ(pid.compute(10.0, 10.0), 0.0);
}

TEST(PIDControllerTest, ProportionalAction) {
    PIDController pid(2.0, 0.0, 0.0, 0.1);
    pid.reset();
    const double u = pid.compute(10.0, 0.0);
    EXPECT_DOUBLE_EQ(u, 2.0 * 10.0);
}

TEST(PIDControllerTest, SaturationClamp) {
    PIDController pid(100.0, 0.0, 0.0, 0.1, -5.0, 5.0);
    pid.reset();
    const double u = pid.compute(10.0, 0.0);
    EXPECT_DOUBLE_EQ(u, 5.0);
}

TEST(PIDControllerTest, IntegralAccumulates) {
    PIDController pid(0.0, 1.0, 0.0, 0.1);
    pid.reset();
    const double u1 = pid.compute(1.0, 0.0);
    const double u2 = pid.compute(1.0, 0.0);
    EXPECT_GT(u2, u1);
}

TEST(SimulationTest, ModeAFixedSteps) {
    PlantLinear plant(0.5, 0.2, 0.1, 1.0);
    PIDController pid(2.0, 0.5, 0.1, 0.1);
    auto rows = Simulation::runFixed(plant, pid, 1.0, 10);
    EXPECT_EQ(rows.size(), 10u);
}

TEST(SimulationTest, ModeBUntilError) {
    PlantDiff plant(0.0, 0.0, 0.1);
    PIDController pid(1.0, 0.5, 0.0, 0.1, -100.0, 100.0);
    auto rows = Simulation::runUntilError(plant, pid, 1.0, 1e-2, 500);
    ASSERT_FALSE(rows.empty());
    EXPECT_LE(std::fabs(rows.back().error), 1e-2);
}