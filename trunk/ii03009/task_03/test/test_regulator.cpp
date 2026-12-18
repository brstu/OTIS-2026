/// @file test_regulator.cpp
/// @brief Шесть модульных тестов ПИД-регулятора и замкнутого контура для варианта 8.

#include <gtest/gtest.h>
#include <array>
#include <cmath>

#include "pid_regulator.h"
#include "../../task_01/src/Model1_8.h"

TEST(PidLaw, FirstStepIsProportionalPlusIntegral) {
    PidRegulator pid(2.0, 0.5, 0.2, 1.0, -10.0, 10.0);
    EXPECT_DOUBLE_EQ(pid.compute(1.0, 0.0), 2.5);
}

TEST(PidLaw, SecondStepUsesErrorHistory) {
    PidRegulator pid(2.0, 0.5, 0.2, 1.0, -10.0, 10.0);
    pid.compute(1.0, 0.0);
    EXPECT_NEAR(pid.compute(1.0, 0.5), 1.65, 1e-12);
}

TEST(PidLimits, RespectsActuatorLimits) {
    PidRegulator upper(100.0, 0.0, 0.0, 1.0, -5.0, 5.0);
    EXPECT_DOUBLE_EQ(upper.compute(50.0, 0.0), 5.0);
    PidRegulator lower(100.0, 0.0, 0.0, 1.0, -5.0, 5.0);
    EXPECT_DOUBLE_EQ(lower.compute(-50.0, 0.0), -5.0);
}

TEST(PidReset, RestoresInitialState) {
    PidRegulator pid(2.0, 0.5, 0.2, 1.0, -10.0, 10.0);
    pid.compute(1.0, 0.0);
    pid.compute(1.0, 0.5);
    pid.reset();
    PidRegulator fresh(2.0, 0.5, 0.2, 1.0, -10.0, 10.0);
    EXPECT_DOUBLE_EQ(pid.compute(1.0, 0.0), fresh.compute(1.0, 0.0));
}

TEST(ClosedLoop, FollowsReferenceTrajectory) {
    PidRegulator pid(0.5, 0.2, 0.1, 1.0, -100.0, 100.0);
    Model1_8 plant(0.4, 0.2, 0.3, 0.2);

    const std::array<double, 5> expectedU{{7.0, 7.32, 7.2412, 7.471792, 7.58229872}};
    const std::array<double, 5> expectedY{{2.1, 4.436, 5.83076, 6.9092816, 7.698912656}};

    double y = 0.0;
    double uPrev1 = 0.0;
    double uPrev2 = 0.0;

    for (std::size_t t = 0; t < expectedU.size(); ++t) {
        const double u = pid.compute(10.0, y);
        EXPECT_NEAR(u, expectedU[t], 1e-9) << "такт " << t;
        y = plant.calculateStep(u, uPrev1, uPrev2);
        uPrev2 = uPrev1;
        uPrev1 = u;
        EXPECT_NEAR(y, expectedY[t], 1e-9) << "такт " << t;
    }
}

TEST(ClosedLoop, ReachesSetpointWithinEps) {
    PidRegulator pid(0.5, 0.2, 0.1, 1.0, -100.0, 100.0);
    Model1_8 plant(0.4, 0.2, 0.3, 0.2);

    const double w = 10.0;
    const double eps = 0.05;
    double y = 0.0;
    double uPrev1 = 0.0;
    double uPrev2 = 0.0;
    int steps = 0;

    for (int t = 0; t < 100; ++t) {
        const double u = pid.compute(w, y);
        y = plant.calculateStep(u, uPrev1, uPrev2);
        uPrev2 = uPrev1;
        uPrev1 = u;
        ++steps;
        if (std::fabs(w - y) < eps) break;
    }

    EXPECT_LT(steps, 100) << "установившийся режим не достигнут";
    EXPECT_LT(std::fabs(w - y), eps);
}