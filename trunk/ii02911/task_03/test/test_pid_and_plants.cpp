#include "pid_controller.h"
#include "plant_models.h"
#include "simulation.h"

#include <gtest/gtest.h>
#include <cmath>
#include <functional>
#include <memory>
#include <string>

struct PlantTestCase {
    std::string label;
    std::function<std::unique_ptr<ControlledPlant>()> makePlant;
    double dt;
    double u;
    double expectedFirstY;
};

class PlantVariant30Test : public ::testing::TestWithParam<PlantTestCase> {};

TEST_P(PlantVariant30Test, ComputesFirstStepAndResets) {
    const auto& param = GetParam();
    auto plant = param.makePlant();

    const double y1 = plant->step(param.u, param.dt);
    EXPECT_NEAR(y1, param.expectedFirstY, 1e-9);
    EXPECT_NEAR(plant->output(), param.expectedFirstY, 1e-9);

    plant->reset();
    EXPECT_DOUBLE_EQ(plant->output(), 0.0);
}

INSTANTIATE_TEST_SUITE_P(
    Variant30Models,
    PlantVariant30Test,
    ::testing::Values(
        PlantTestCase{
            "Model1_9",
            []() { return std::make_unique<PlantModel1_9>(0.5, 0.1, 0.05, 0.4); },
            0.1, 2.0, 0.8
        },
        PlantTestCase{
            "Model2_6",
            []() { return std::make_unique<PlantModel2_6>(0.1, 0.2, 0.5); },
            0.1, 2.0, 2.0
        },
        PlantTestCase{
            "Model3_9",
            []() { return std::make_unique<PlantModel3_9>(2.0); },
            0.5, 0.0, 0.0
        }
    )
);

TEST(PidControllerTest, ClampsOutputAndRunsBothModes) {
    PidConfig cfg{1.2, 0.5, 0.05, 0.1, -10.0, 10.0};
    DiscretePidController pid(cfg);
    PlantModel3_9 plant(1.5);

    SimulationParams fixedParams;
    fixedParams.mode = SimulationMode::FixedSteps;
    fixedParams.setpoint = 5.0;
    fixedParams.dt = cfg.dt;
    fixedParams.steps = 25;

    const auto fixedRes = runSimulation(plant, pid, fixedParams);
    ASSERT_EQ(fixedRes.size(), 25u);
    for (const auto& sample : fixedRes) {
        EXPECT_GE(sample.control, cfg.uMin);
        EXPECT_LE(sample.control, cfg.uMax);
    }

    SimulationParams epsParams = fixedParams;
    epsParams.mode = SimulationMode::TargetError;
    epsParams.epsilon = 0.2;
    epsParams.maxSteps = 500;

    const auto epsRes = runSimulation(plant, pid, epsParams);
    ASSERT_FALSE(epsRes.empty());
    EXPECT_LE(std::abs(epsRes.back().error), epsParams.epsilon);
}

TEST(PidControllerTest, RejectsInvalidConfig) {
    EXPECT_THROW(DiscretePidController(PidConfig{1.0, 0.1, 0.0, 0.0, -5.0, 5.0}),
                 std::invalid_argument);
    EXPECT_THROW(DiscretePidController(PidConfig{1.0, 0.1, 0.0, 0.1, 10.0, 5.0}),
                 std::invalid_argument);
}
