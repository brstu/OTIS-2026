#include <gtest/gtest.h>
#include "pid_controller.hpp"

TEST(PIDControllerTest, OutputIsLimited) {
    PIDController pid({10.0, 0.0, 0.0, 1.0}, {-1.0, 1.0, true});
    EXPECT_LE(pid.update(100.0, 0.0), 1.0);
    EXPECT_GE(pid.lastOutput(), -1.0);
}

TEST(PIDControllerTest, ResetClearsHistory) {
    PIDController pid({1.0, 0.1, 0.0, 1.0}, {-5.0, 5.0, true});
    pid.update(1.0, 0.0);
    pid.reset();
    EXPECT_DOUBLE_EQ(pid.lastOutput(), 0.0);
}

TEST(PIDControllerTest, AntiWindupStoresLimitedOutput) {
    PIDController pid({2.0, 2.0, 0.0, 1.0}, {-1.0, 1.0, true});
    const double u = pid.update(10.0, 0.0);
    EXPECT_DOUBLE_EQ(u, 1.0);
    EXPECT_DOUBLE_EQ(pid.lastOutput(), 1.0);
}
