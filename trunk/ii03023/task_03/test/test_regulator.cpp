/**
 * @file test_regulator.cpp
 * @brief unit tests for discrete incremental pid regulator.
 */

#include <gtest/gtest.h>
#include "regulator.hpp"

using namespace std;

TEST(RegulatorSuite, ProportionalResponse) {
    DiscretePID pid({1.5, 0.0, 0.0, 1.0}, {-50.0, 50.0, true});
    EXPECT_NEAR(pid.update(10.0, 0.0), 15.0, 1e-9);
    EXPECT_NEAR(pid.update(10.0, 4.0), 9.0, 1e-9);
}

TEST(RegulatorSuite, FullPIDIncrement) {
    DiscretePID pid({1.0, 0.4, 0.2, 1.0}, {-100.0, 100.0, true});
    // e0 = 5 -> du = 1*5 + 0.4*5 + 0.2*5 = 8.0
    EXPECT_NEAR(pid.update(5.0, 0.0), 8.0, 1e-9);
    // e1 = 2, e0 = 5 -> du = 1*(2-5) + 0.4*2 + 0.2*(2 - 10 + 0) = -3 + 0.8 - 1.6 = -3.8 -> 4.2
    EXPECT_NEAR(pid.update(5.0, 3.0), 4.2, 1e-9);
}

TEST(RegulatorSuite, SaturationAndAntiWindupModes) {
    DiscretePID aw_on({4.0, 1.5, 0.0, 1.0}, {-12.0, 12.0, true});
    EXPECT_DOUBLE_EQ(aw_on.update(30.0, 0.0), 12.0);
    EXPECT_DOUBLE_EQ(aw_on.lastOutput(), 12.0);

    DiscretePID aw_off({4.0, 1.5, 0.0, 1.0}, {-12.0, 12.0, false});
    EXPECT_DOUBLE_EQ(aw_off.update(30.0, 0.0), 12.0);
    EXPECT_GT(aw_off.lastOutput(), 12.0);
}

TEST(RegulatorSuite, ClearStateAndUpdateConfig) {
    DiscretePID pid({1.0, 0.2, 0.1, 0.5}, {-20.0, 20.0, true});
    pid.update(10.0, 0.0);
    pid.clearState(0.0);
    EXPECT_DOUBLE_EQ(pid.lastOutput(), 0.0);

    pid.applyGains({2.0, 0.5, 0.1, 0.25});
    pid.applyBounds({-30.0, 30.0, false});
    EXPECT_DOUBLE_EQ(pid.gains().kp, 2.0);
    EXPECT_DOUBLE_EQ(pid.gains().dt, 0.25);
    EXPECT_DOUBLE_EQ(pid.bounds().high, 30.0);
    EXPECT_FALSE(pid.bounds().anti_windup);
}
