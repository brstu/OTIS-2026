#include <gtest/gtest.h>
#include <cmath>
#include "pid_controller.h"
#include "model.h"

TEST(PIDControllerTest, ProportionalOnly) {
    PIDController pid(1.0, 0.0, 0.0, 1.0, -1000, 1000);

    double u = pid.step(10.0, 0.0);
    EXPECT_NEAR(u, 10.0, 1e-6);
}

TEST(PIDControllerTest, OutputClamping) {
    PIDController pid(10.0, 0.0, 0.0, 1.0, 0.0, 5.0);

    double u = pid.step(100.0, 0.0);
    EXPECT_NEAR(u, 5.0, 1e-6);

    PIDController pid2(10.0, 0.0, 0.0, 1.0, -5.0, 5.0);
    double u2 = pid2.step(-100.0, 0.0);
    EXPECT_NEAR(u2, -5.0, 1e-6);
}

TEST(PIDControllerTest, Reset) {
    PIDController pid(1.0, 0.0, 0.0, 1.0, -1000, 1000);

    pid.step(10.0, 0.0);
    pid.reset();

    double u = pid.step(10.0, 0.0);
    EXPECT_NEAR(u, 10.0, 1e-6);
}

TEST(PIDControllerTest, IntegralAccumulation) {
    PIDController pid(0.0, 1.0, 0.0, 1.0, -1000, 1000);

    double u1 = pid.step(10.0, 0.0);
    EXPECT_NEAR(u1, 10.0, 1e-6);

    double u2 = pid.step(10.0, 0.0);
    EXPECT_NEAR(u2, 20.0, 1e-6);
}

TEST(ModelTest, Model1_1) {
    model1_1 m(0.9, 0.1);
    double y = m.step(0.0, 10.0);
    EXPECT_NEAR(y, 1.0, 1e-6);

    y = m.step(1.0, 10.0);
    EXPECT_NEAR(y, 0.9 * 1.0 + 0.1 * 10.0, 1e-6);
}

TEST(ModelTest, Model2_3_Deadzone) {
    model2_3 m(0.9, 0.1, 2.0);

    double y = m.step(0.0, 1.0);
    EXPECT_NEAR(y, 0.0, 1e-6);

    y = m.step(0.0, 5.0);
    EXPECT_NEAR(y, 0.1 * 3.0, 1e-6);
}


TEST(ModelTest, Model3_5) {
    model3_5 m(1.0, 1.0);

    double y = m.step(0.0, M_PI / 2.0);
    EXPECT_NEAR(y, 1.0, 1e-6);
}

TEST(IntegrationTest, ClosedLoopControl) {
    model1_1 plant(0.9, 0.1);
    PIDController pid(10.0, 0.1, 0.01, 1.0, 0.0, 100.0);

    double setpoint = 50.0;
    double y = 0.0;

    for (int i = 0; i < 1000; ++i) {
        double u = pid.step(setpoint, y);
        y = plant.step(y, u);
    }

    EXPECT_NEAR(y, setpoint, 1.0);
}