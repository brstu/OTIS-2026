#include <gtest/gtest.h>
#include <array>
#include <cmath>

#include "PIDController.h"
#include "Plants.h"

TEST(PIDMath, FirstStepIsDirectTerm) {
    PIDController pid(2.0, 0.5, 0.2, 1.0, -10.0, 10.0);
    EXPECT_DOUBLE_EQ(pid.calculate(1.0, 0.0), 2.7);
}

TEST(PIDMath, SecondStepUsesErrorHistory) {
    PIDController pid(2.0, 0.5, 0.2, 1.0, -10.0, 10.0);
    pid.calculate(1.0, 0.0);
    EXPECT_NEAR(pid.calculate(1.0, 0.5), 2.7 - 1.05, 1e-12);
}

TEST(PIDClamp, RespectsActuatorLimits) {
    PIDController pid(100.0, 0.0, 0.0, 1.0, -5.0, 5.0);
    EXPECT_DOUBLE_EQ(pid.calculate(50.0, 0.0), 5.0);
    EXPECT_DOUBLE_EQ(pid.calculate(50.0, 0.0), 5.0);
}

TEST(PIDReset, RestoresInitialState) {
    PIDController pid(2.0, 0.5, 0.2, 1.0, -10.0, 10.0);
    pid.calculate(1.0, 0.0);
    pid.reset();
    EXPECT_DOUBLE_EQ(pid.calculate(1.0, 0.0), 2.7);
}

TEST(PIDClosedLoop, FollowsReferenceTrajectory) {
    PIDController pid(0.3, 0.1, 0.1, 1.0, -100.0, 100.0);
    LinearPlant plant(0.5, 0.3, 1.0, 0.5);

    const std::array<double, 4> expectedU{{5.0, 4.25, 2.4875, 1.345625}};
    const std::array<double, 4> expectedY{{1.5, 7.025, 11.00875, 10.5205625}};

    double y = 0;
    for (std::size_t t = 0; t < expectedY.size(); ++t) {
        double u = pid.calculate(10.0, y);
        EXPECT_NEAR(u, expectedU[t], 1e-4) << "step " << t;
        y = plant.step(u);
        EXPECT_NEAR(y, expectedY[t], 1e-4) << "step " << t;
    }
}

TEST(PIDClosedLoop, ReachesSetpointWithinEps) {
    PIDController pid(0.3, 0.1, 0.1, 1.0, -100.0, 100.0);
    LinearPlant plant(0.5, 0.3, 1.0, 0.5);
    const double w = 10.0;
    double y = 0;
    for (int t = 0; t < 25; t++)
        y = plant.step(pid.calculate(w, y));
    EXPECT_NEAR(w - y, 0.0, 0.05);
}