#include <gtest/gtest.h>
#include <cmath>
#include "../src/PidController.h"
#include "../src/Models.h"

TEST(PidMathVerification, FirstStepExactCalculation) {
    const double kp = 2.0;
    const double ki = 1.0;
    const double kd = 0.5;
    const double dt = 0.5;

    PidController pid(kp, ki, kd, dt, -100.0, 100.0);

    const double target = 1.0;
    const double current = 0.0;
    // Ожидаемое u0 = 1.0 * (2.0 + 1.0*0.5 + 0.5/0.5) = 3.5
    const double expectedU = 3.5;
    const double actualU = pid.compute(target, current);

    EXPECT_NEAR(actualU, expectedU, 1e-6);
}

TEST(PidMathVerification, SecondStepHistoryCalculation) {
    const double kp = 2.0;
    const double ki = 1.0;
    const double kd = 0.5;
    const double dt = 0.5;

    PidController pid(kp, ki, kd, dt, -100.0, 100.0);

    // Шаг 0: e0 = 1.0 -> u0 = 3.5
    pid.compute(1.0, 0.0);

    // Шаг 1: target = 1.0, current = 0.5 -> e1 = 0.5
    // u1 = 3.5 - 2.25 = 1.25
    const double expectedU1 = 1.25;
    const double actualU1 = pid.compute(1.0, 0.5);

    EXPECT_NEAR(actualU1, expectedU1, 1e-6);
}

TEST(PidActuatorLimits, EnforcesSaturationBounds) {
    const double minBound = -12.0;
    const double maxBound = 12.0;
    PidController pid(100.0, 10.0, 5.0, 0.1, minBound, maxBound);

    EXPECT_DOUBLE_EQ(pid.compute(1000.0, 0.0), maxBound);
    EXPECT_DOUBLE_EQ(pid.compute(-1000.0, 0.0), minBound);
}

TEST(PidStateManagement, ResetRestoresCleanState) {
    PidController pid(2.0, 1.0, 0.5, 0.5, -100.0, 100.0);

    pid.compute(5.0, 1.0);
    pid.reset();

    const double uAfterReset = pid.compute(1.0, 0.0);
    EXPECT_NEAR(uAfterReset, 3.5, 1e-6);
}

TEST(ClosedLoopSimulation, LinearModelReachesTargetWithinEpsilon) {
    Model1_7 plant(0.5, 0.4, 0.2, 0.1);
    // Kp = 1.2, Ki = 0.6, Kd = 0.05
    PidController pid(1.2, 0.6, 0.05, 0.1, -100.0, 100.0);

    const double setpoint = 10.0;
    const double eps = 0.05;
    double y = 0.0;

    for (int i = 0; i < 300; ++i) {
        const double u = pid.compute(setpoint, y);
        y = plant.nextStep(u);
    }

    EXPECT_NEAR(setpoint - y, 0.0, eps);
}

TEST(ClosedLoopSimulation, DifferentialModelStabilizes) {
    const double dt = 0.1;
    Model3_1 plant(0.5, dt, 1.0);
    // Kp = 1.5, Ki = 0.6, Kd = 0.05
    PidController pid(1.5, 0.6, 0.05, dt, -100.0, 100.0);

    const double setpoint = 5.0;
    double y = 0.0;

    for (int i = 0; i < 300; ++i) {
        const double u = pid.compute(setpoint, y);
        y = plant.nextStep(u);
    }

    EXPECT_NEAR(y, setpoint, 0.1);
}