#include <gtest/gtest.h>
#include <cmath>

#include "Model1_4.h"
#include "Model2_8.h"
#include "Model3_2.h"
#include "PidController.h"

TEST(PidControllerTest, ReachesSetpointOnModel3_2) {
  Model3_2 plant(0.5, 0.1);
  PidController pid(2.4, 1.6, 0.1, 0.1, -100.0, 300.0);

  double target = 50.0;
  double y = 0.0;
  for (int k = 0; k < 200; ++k) {
    double u = pid.compute(target, y);
    y = plant.calculateNext(u, k);
  }

  EXPECT_NEAR(y, target, 1.0);
}

TEST(PidControllerTest, ClampsOutputToActuatorLimits) {
  PidController pid(50.0, 20.0, 5.0, 0.1, -10.0, 25.0);
  double u_high = pid.compute(100.0, 0.0);
  EXPECT_LE(u_high, 25.0);
  EXPECT_GE(u_high, -10.0);

  pid.reset();
  double u_low = pid.compute(-100.0, 0.0);
  EXPECT_GE(u_low, -10.0);
  EXPECT_LE(u_low, 25.0);
}

TEST(PidControllerTest, ResetClearsState) {
  PidController pid(2.0, 1.0, 0.5, 0.1);
  pid.compute(40.0, 0.0);
  EXPECT_NE(pid.getCurrentOutput(), 0.0);

  pid.reset();
  EXPECT_DOUBLE_EQ(pid.getCurrentOutput(), 0.0);
  EXPECT_DOUBLE_EQ(pid.getLastError(), 0.0);
}

TEST(SimulationModesTest, ModeBStopsWithinEpsilon) {
  Model3_2 plant(0.5, 0.1);
  PidController pid(2.4, 1.6, 0.1, 0.1, -100.0, 300.0);

  double target = 30.0;
  double eps = 0.1;
  double y = 0.0;
  int steps_taken = 0;

  for (int k = 0; k < 500; ++k) {
    ++steps_taken;
    double u = pid.compute(target, y);
    y = plant.calculateNext(u, k);
    if (std::abs(target - y) <= eps) {
      break;
    }
  }

  EXPECT_LT(steps_taken, 500);
  EXPECT_LE(std::abs(target - y), eps);
}

TEST(PlantSwitchTest, AllModelsProduceFiniteValues) {
  Model1_4 m1(0.6, 0.3);
  Model2_8 m2(0.5, 0.4, 0.05);
  Model3_2 m3(0.5, 0.1);

  EXPECT_FALSE(std::isnan(m1.calculateNext(1.0, 0)));
  EXPECT_FALSE(std::isnan(m2.calculateNext(1.0, 0)));
  EXPECT_FALSE(std::isnan(m3.calculateNext(1.0, 0)));
}