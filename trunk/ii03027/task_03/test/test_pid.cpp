#include <gtest/gtest.h>
#include "../src/pid.h"

TEST(PIDTest, ProportionalAction) {
    PID pid(2.0, 0.0, 0.0, 0.1, -100, 100);
    double u = pid.compute(10.0, 5.0); 
    EXPECT_DOUBLE_EQ(u, 10.0);
}

TEST(PIDTest, OutputLimits) {
    PID pid(10.0, 0.0, 0.0, 0.1, -5.0, 5.0);
    double u = pid.compute(10.0, 0.0); 
    EXPECT_DOUBLE_EQ(u, 5.0);
}

TEST(PIDTest, ResetFunction) {
    PID pid(1.0, 1.0, 1.0, 0.1, -100, 100);
    pid.compute(10.0, 0.0);
    pid.reset();
    double u = pid.compute(0.0, 0.0); 
    EXPECT_DOUBLE_EQ(u, 0.0);
}