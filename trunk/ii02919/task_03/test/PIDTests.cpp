#include <gtest/gtest.h>
#include "PIDController.h"
#include "Plant.h"
#include "Simulation.h"

TEST(PIDTest, ZeroErrorZeroOutput) {
    PIDController pid(1.0, 0.0, 0.0, 0.1, -10, 10);
    EXPECT_DOUBLE_EQ(pid.compute(0.0, 0.0), 0.0);
}

TEST(PIDTest, ProportionalResponse) {
    PIDController pid(2.0, 0.0, 0.0, 0.1, -100, 100);
    double u = pid.compute(10.0, 0.0);
    EXPECT_GT(u, 0.0);
}

TEST(PIDTest, OutputLimits) {
    PIDController pid(1000.0, 0.0, 0.0, 0.1, -5, 5);
    double u = pid.compute(100.0, 0.0);
    EXPECT_LE(u, 5.0);
    EXPECT_GE(u, -5.0);
}

TEST(PlantTest, LinearStep) {
    LinearPlant p;
    double y = p.step(1.0);
    EXPECT_GT(y, 0.0);
}

TEST(SimulationTest, ModeAStopsAtN) {
    LinearPlant plant;
    PIDController pid(1.0, 0.1, 0.0, 0.1, -100, 100);
    auto data = runSimulation(plant, pid, 10.0, 0.1, {0, 50, 0.1});
    EXPECT_EQ(data.size(), 50u);
}

TEST(SimulationTest, ModeBConverges) {
    LinearPlant plant;
    PIDController pid(2.0, 0.5, 0.0, 0.1, -100, 100);
    auto data = runSimulation(plant, pid, 10.0, 0.1, {1, 1000, 0.5});
    EXPECT_LT(data.size(), 1000u);
}
