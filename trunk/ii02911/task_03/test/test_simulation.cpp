#include <gtest/gtest.h>
#include <cmath>
#include <memory>
#include "Model1_9.h"
#include "Model2_6.h"
#include "Model3_9.h"
#include "simulation.hpp"

TEST(SimulationTest, Model19ProducesFiniteRows) {
    Model1_9 model(0.5, 0.3, 0.1, 1.0);
    PIDController pid({0.2, 0.01, 0.0, 0.1}, {-1.0, 1.0, true});
    SimulationSettings s{StopMode::FixedSteps, 10, 0.01, 0.5, 0.1, 0.0};
    auto result = Simulation::run(model, pid, s);
    ASSERT_EQ(result.count, 10);
    for (int i = 0; i < result.count; ++i)
        EXPECT_TRUE(std::isfinite(result.rows[i].output));
    Simulation::release(result);
}

TEST(SimulationTest, Model26CanBeSimulated) {
    Model2_6 model(0.4, 0.2, 0.8);
    PIDController pid({0.1, 0.0, 0.0, 0.1}, {-0.5, 0.5, true});
    SimulationSettings s{StopMode::FixedSteps, 5, 0.01, 0.2, 0.1, 0.0};
    auto result = Simulation::run(model, pid, s);
    EXPECT_GT(result.count, 0);
    Simulation::release(result);
}

TEST(SimulationTest, Model39CanReachToleranceForZeroSetpoint) {
    Model3_9 model(0.5);
    PIDController pid({0.2, 0.0, 0.0, 0.1}, {-1.0, 1.0, true});
    SimulationSettings s{StopMode::ByTolerance, 10, 0.001, 0.0, 0.1, 0.0};
    auto result = Simulation::run(model, pid, s);
    EXPECT_TRUE(result.reachedTolerance);
    Simulation::release(result);
}
