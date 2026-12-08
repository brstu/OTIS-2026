
#include <gtest/gtest.h>

#include "../src/Simulation.h"
#include "../src/Model39.h"

#include <memory>

// Проверка фиксированного количества шагов
TEST(SimulationTests, FixedNumberOfSteps)
{
    auto model = std::make_unique<Model39>(0.0, 1.0, 0.1);

    PIDController pid(1.0, 0.0, 0.0);

    Simulation simulation(
        std::move(model),
        pid,
        0.1
    );

    simulation.runFixedSteps(5.0, 20);

    const auto& results = simulation.getResults();

    EXPECT_EQ(results.size(), 20);
}

// Проверка сохранения результатов моделирования
TEST(SimulationTests, ResultsContainCorrectData)
{
    auto model = std::make_unique<Model39>(0.0, 1.0, 0.1);

    PIDController pid(1.0, 0.0, 0.0);

    Simulation simulation(
        std::move(model),
        pid,
        0.1
    );

    simulation.runFixedSteps(5.0, 10);

    const auto& results = simulation.getResults();

    ASSERT_EQ(results.size(), 10);

    EXPECT_DOUBLE_EQ(results[0].time, 0.0);
    EXPECT_DOUBLE_EQ(results[0].setpoint, 5.0);
    EXPECT_DOUBLE_EQ(
        results[0].error,
        results[0].setpoint - results[0].output
    );
}

// Проверка режима достижения заданной точности
TEST(SimulationTests, StopsWhenErrorIsSmallEnough)
{
    auto model = std::make_unique<Model39>(0.0, 1.0, 0.1);

    PIDController pid(10.0, 1.0, 0.0);

    Simulation simulation(
        std::move(model),
        pid,
        0.1
    );

    simulation.runUntilError(1.0, 0.1, 1000);

    const auto& results = simulation.getResults();

    ASSERT_FALSE(results.empty());

    EXPECT_LE(std::abs(results.back().error), 0.1);
}

// Проверка ограничения максимального количества шагов
TEST(SimulationTests, RespectsMaximumSteps)
{
    auto model = std::make_unique<Model39>(0.0, 1.0, 0.1);

    PIDController pid(0.0, 0.0, 0.0);

    Simulation simulation(
        std::move(model),
        pid,
        0.1
    );

    simulation.runUntilError(100.0, 0.001, 25);

    EXPECT_EQ(simulation.getResults().size(), 25);
}
