#include "models.h"
#include "pid_controller.h"
#include "simulation.h"

#include <gtest/gtest.h>

#include <cmath>
#include <iostream>
#include <sstream>
#include <stdexcept>

TEST(PIDControllerTest, ProportionalComponentIsIncremental)
{
    PIDController pid(2.0, 0.0, 0.0, -100.0, 100.0);
    EXPECT_DOUBLE_EQ(pid.calculate(5.0, 0.1), 10.0);
    EXPECT_DOUBLE_EQ(pid.calculate(3.0, 0.1), 6.0);
}

TEST(PIDControllerTest, IntegralComponentAccumulates)
{
    PIDController pid(0.0, 1.0, 0.0, -100.0, 100.0);
    EXPECT_DOUBLE_EQ(pid.calculate(5.0, 0.1), 0.5);
    EXPECT_DOUBLE_EQ(pid.calculate(5.0, 0.1), 1.0);
}

TEST(PIDControllerTest, DerivativeComponentUsesThreeErrors)
{
    PIDController pid(0.0, 0.0, 1.0, -100.0, 100.0);
    EXPECT_DOUBLE_EQ(pid.calculate(5.0, 0.1), 50.0);
    EXPECT_DOUBLE_EQ(pid.calculate(5.0, 0.1), 0.0);
}

TEST(PIDControllerTest, OutputIsLimited)
{
    PIDController pid(100.0, 0.0, 0.0, -5.0, 5.0);
    EXPECT_DOUBLE_EQ(pid.calculate(10.0, 0.1), 5.0);
    EXPECT_DOUBLE_EQ(pid.calculate(-10.0, 0.1), -5.0);
}

TEST(PIDControllerTest, InvalidLimitsAndTimeStepsThrow)
{
    EXPECT_THROW(PIDController(1.0, 1.0, 1.0, 5.0, 5.0), std::invalid_argument);
    PIDController pid(1.0, 1.0, 1.0, -10.0, 10.0);
    EXPECT_THROW(pid.calculate(1.0, 0.0), std::invalid_argument);
}

TEST(ModelTest, Model14UsesPreviousInput)
{
    Model14 model(0.5, 2.0, 0.0);
    EXPECT_DOUBLE_EQ(model.nextStep(1.0), 2.0);
    EXPECT_DOUBLE_EQ(model.nextStep(1.0), 1.0);
}

TEST(ModelTest, Model26CalculatesNextState)
{
    Model26 model(0.2, 0.3, 0.5, 0.0);
    EXPECT_DOUBLE_EQ(model.nextStep(0.0), 0.0);
    EXPECT_DOUBLE_EQ(model.nextStep(1.0), 0.5);
}

TEST(ModelTest, Model38UsesEulerMethod)
{
    Model38 model(0.5, 0.1, 1.0, 0.1, 0.0);
    EXPECT_NEAR(model.nextStep(1.0), 0.1, 1e-12);
    EXPECT_NEAR(model.nextStep(1.0), 0.1949, 1e-12);
}

TEST(SimulationTest, FixedModeUsesRequestedNumberOfRows)
{
    Model14 model(0.5, 1.0, 0.0);
    PIDController pid(1.0, 0.0, 0.0, -100.0, 100.0);
    SimulationConfig config;
    config.mode = SimulationMode::FixedSteps;
    config.fixedSteps = 5;
    config.setpoint = 10.0;
    const auto result = runSimulation(model, pid, config);
    EXPECT_EQ(result.rows.size(), 6);
    EXPECT_EQ(result.stepsPerformed, 5);
    EXPECT_FALSE(result.settled);
}

TEST(SimulationTest, UntilSettledStopsAtEpsilon)
{
    Model14 model(0.0, 1.0, 0.0);
    PIDController pid(1.0, 0.0, 0.0, -100.0, 100.0);
    SimulationConfig config;
    config.mode = SimulationMode::UntilSettled;
    config.setpoint = 1.0;
    config.epsilon = 0.01;
    config.maximumSteps = 20;
    const auto result = runSimulation(model, pid, config);
    EXPECT_TRUE(result.settled);
    EXPECT_LE(std::abs(result.rows.back().error), 0.01);
}

TEST(SimulationTest, RejectsInvalidConfiguration)
{
    Model14 model(0.5, 1.0, 0.0);
    PIDController pid(1.0, 0.0, 0.0, -100.0, 100.0);
    SimulationConfig config;
    config.dt = 0.0;
    EXPECT_THROW(runSimulation(model, pid, config), std::invalid_argument);
}

TEST(SimulationTest, PrintsFramedTableInsteadOfCsvRows)
{
    SimulationResult result;
    result.rows.push_back({0, 0.0, 20.0, 4.1, 15.9, 4.1});

    std::ostringstream output;
    std::streambuf* previousBuffer = std::cout.rdbuf(output.rdbuf());
    printSimulation(result);
    std::cout.rdbuf(previousBuffer);

    EXPECT_NE(output.str().find("РЕЗУЛЬТАТЫ СИМУЛЯЦИИ"), std::string::npos);
    EXPECT_NE(output.str().find("+----------+"), std::string::npos);
    EXPECT_EQ(output.str().find("0,0.000"), std::string::npos);
}
