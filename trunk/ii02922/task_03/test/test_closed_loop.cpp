#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <string>
#include <vector>

#include "Model1_1.h"
#include "Model2_5.h"
#include "Model3_9.h"
#include "PIDController.h"
#include "Simulation.h"
#include "StabilityAnalyzer.h"

namespace {

constexpr double kDt = 1.0;
constexpr double kUMin = -100.0;
constexpr double kUMax = 100.0;
constexpr double kEpsilon = 0.05;

SimulationRequest fixedRequest(double w, int steps) {
    SimulationRequest request;
    request.setpoint = w;
    request.mode = SimulationMode::FixedSteps;
    request.steps = steps;
    request.epsilon = kEpsilon;
    request.maxSteps = steps;
    request.dt = kDt;
    return request;
}

SimulationRequest untilRequest(double w, int maxSteps) {
    SimulationRequest request;
    request.setpoint = w;
    request.mode = SimulationMode::UntilError;
    request.epsilon = kEpsilon;
    request.maxSteps = maxSteps;
    request.steps = 0;
    request.dt = kDt;
    return request;
}

void expectClosedLoopSettles(Model& plant, double kp, double ki, double kd,
                             double w) {
    PIDController controller(kp, ki, kd, kDt, kUMin, kUMax);
    const SimulationResult result =
        ClosedLoopSimulator::run(plant, controller, fixedRequest(w, 50));

    ASSERT_EQ(result.samples.size(), 51u);
    EXPECT_TRUE(result.metrics.settled)
        << "w = " << w << ", |e_N| = " << result.metrics.steadyError;
    EXPECT_LE(std::fabs(result.samples.back().error), kEpsilon);
    EXPECT_NEAR(result.metrics.finalOutput, w, 0.05);
    EXPECT_LT(result.metrics.overshootPercent, 2.0);
    EXPECT_GT(result.metrics.iae, 0.0);
    for (const SimulationSample& s : result.samples) {
        EXPECT_GE(s.control, kUMin);
        EXPECT_LE(s.control, kUMax);
    }
}

}  // namespace

// ---------------------------------------------------------------------------
// Математические модели варианта 11 (переиспользуются из ЛР1)
// ---------------------------------------------------------------------------

TEST(ModelsTest, Model11IsFirstOrderLinearPlant) {
    Model1_1 plant(0.8, 1.0);
    EXPECT_EQ(plant.name(), "Model 1.1");
    EXPECT_TRUE(plant.isStable());
    EXPECT_DOUBLE_EQ(plant.characteristicRoot(), 0.8);

    plant.reset();
    // y(1) = 0.8*0 + 1.0*2 = 2.
    EXPECT_DOUBLE_EQ(plant.step(2.0, 1.0), 2.0);
    // y(2) = 0.8*2 + 1.0*2 = 3.6.
    EXPECT_NEAR(plant.step(2.0, 1.0), 3.6, 1e-12);

    plant.reset();
    EXPECT_DOUBLE_EQ(plant.step(0.0, 1.0), 0.0);
}

TEST(ModelsTest, Model25IsNonlinearDryFrictionPlant) {
    Model2_5 plant(0.85, 1.2);
    EXPECT_EQ(plant.name(), "Model 2.5");
    EXPECT_TRUE(plant.isStable());
    EXPECT_DOUBLE_EQ(plant.characteristicRoot(), 0.85);

    plant.reset();
    EXPECT_DOUBLE_EQ(plant.step(0.0, 1.0), 0.0);

    const double friction = 1.2 * (1.0 - std::exp(-1.0));
    EXPECT_NEAR(plant.step(1.0, 1.0), friction, 1e-12);
    EXPECT_NEAR(plant.step(1.0, 1.0), 0.85 * friction + friction, 1e-12);

    // Нечётность нелинейной характеристики: f(-u) = -f(u).
    plant.reset();
    const double positive = plant.step(1.0, 1.0);
    plant.reset();
    const double negative = plant.step(-1.0, 1.0);
    EXPECT_NEAR(negative, -positive, 1e-12);

    // Предельное статическое значение: b/(1-a) = 1.2/0.15 = 8.0.
    plant.reset();
    double y = 0.0;
    for (int i = 0; i < 500; ++i) {
        y = plant.step(100.0, 1.0);
    }
    EXPECT_NEAR(y, 8.0, 1e-9);
}

TEST(ModelsTest, Model39IsIntegratingTanhRatePlant) {
    Model3_9 plant(1.0);
    EXPECT_EQ(plant.name(), "Model 3.9");
    EXPECT_TRUE(plant.isStable());

    plant.reset();
    // y(1) = 0 + 2 * tanh(1).
    EXPECT_NEAR(plant.step(1.0, 2.0), 2.0 * std::tanh(1.0), 1e-12);
    // Обратное управление возвращает выход к нулю.
    EXPECT_NEAR(plant.step(-1.0, 2.0), 0.0, 1e-12);

    plant.reset();
    EXPECT_NEAR(plant.step(1.0, 0.5), 0.5 * std::tanh(1.0), 1e-12);

    plant.reset();
    EXPECT_DOUBLE_EQ(plant.step(0.0, 1.0), 0.0);
}

TEST(ModelsTest, StabilityAnalyzerChecksUnitCircleCondition) {
    EXPECT_TRUE(StabilityAnalyzer::isStableFirstOrder(0.8));
    EXPECT_TRUE(StabilityAnalyzer::isStableFirstOrder(-0.8));
    EXPECT_TRUE(StabilityAnalyzer::isStableFirstOrder(0.0));
    EXPECT_FALSE(StabilityAnalyzer::isStableFirstOrder(1.0));
    EXPECT_FALSE(StabilityAnalyzer::isStableFirstOrder(-1.0));
    EXPECT_FALSE(StabilityAnalyzer::isStableFirstOrder(1.5));

    EXPECT_NE(StabilityAnalyzer::verdict(0.8).find("устойчива"),
              std::string::npos);
    EXPECT_NE(StabilityAnalyzer::verdict(1.2).find("НЕУСТОЙЧИВА"),
              std::string::npos);
}

// ---------------------------------------------------------------------------
// Замкнутый контур: настроенные регуляторы для разных уставок
// ---------------------------------------------------------------------------

TEST(ClosedLoopTest, Model11TracksNominalAndAlternateSetpoints) {
    Model1_1 plant;
    // Коэффициенты, найденные автонастройкой при w = 10.
    expectClosedLoopSettles(plant, 0.5, 0.126, 0.0, 10.0);
    expectClosedLoopSettles(plant, 0.5, 0.126, 0.0, 20.0);
}

TEST(ClosedLoopTest, Model25TracksNominalAndAlternateSetpoints) {
    Model2_5 plant;
    // Коэффициенты, найденные автонастройкой при w = 6.
    expectClosedLoopSettles(plant, 2.0, 0.0579, 0.0, 6.0);
    expectClosedLoopSettles(plant, 2.0, 0.0579, 0.0, 4.0);
}

TEST(ClosedLoopTest, Model39TracksNominalAndAlternateSetpoints) {
    Model3_9 plant;
    // Коэффициенты, найденные автонастройкой при w = 10.
    expectClosedLoopSettles(plant, 1.5, 0.0, 0.07, 10.0);
    expectClosedLoopSettles(plant, 1.5, 0.0, 0.07, 15.0);
}

TEST(ClosedLoopTest, Model11HandlesNegativeSetpoint) {
    Model1_1 plant;
    // Отрицательное задание: контур симметричен по знаку ошибки.
    PIDController controller(0.5, 0.126, 0.0, kDt, kUMin, kUMax);
    const SimulationResult result =
        ClosedLoopSimulator::run(plant, controller, fixedRequest(-5.0, 50));

    EXPECT_TRUE(result.metrics.settled);
    EXPECT_NEAR(result.metrics.finalOutput, -5.0, 0.05);
    EXPECT_LT(result.metrics.overshootPercent, 2.0);
}

TEST(ClosedLoopTest, ModeBStopsWithinConfiguredBudgetForAllTunedPlants) {
    struct Case {
        Model* plant;
        double kp;
        double ki;
        double kd;
        double w;
        int expectedSteps;
    };

    Model1_1 model11;
    Model2_5 model25;
    Model3_9 model39;

    const Case cases[] = {
        {&model11, 0.5, 0.126, 0.0, 10.0, 6},
        {&model11, 0.5, 0.126, 0.0, 20.0, 6},
        {&model25, 2.0, 0.0579, 0.0, 6.0, 11},
        {&model25, 2.0, 0.0579, 0.0, 4.0, 5},
        {&model39, 1.5, 0.0, 0.07, 10.0, 11},
        {&model39, 1.5, 0.0, 0.07, 15.0, 16},
    };

    for (const Case& c : cases) {
        PIDController controller(c.kp, c.ki, c.kd, kDt, kUMin, kUMax);
        const SimulationResult result =
            ClosedLoopSimulator::run(*c.plant, controller,
                                     untilRequest(c.w, 10000));

        EXPECT_TRUE(result.stoppedByEpsilon) << "w = " << c.w;
        EXPECT_EQ(result.stepsExecuted, c.expectedSteps) << "w = " << c.w;
        EXPECT_LT(std::fabs(result.samples.back().error), kEpsilon)
            << "w = " << c.w;
        EXPECT_TRUE(result.metrics.settled) << "w = " << c.w;
        EXPECT_EQ(result.metrics.settlingStep, result.stepsExecuted)
            << "w = " << c.w;
    }
}

TEST(ClosedLoopTest, SimulatorResetsPlantAndControllerBetweenRuns) {
    Model1_1 plant;
    PIDController controller(0.5, 0.126, 0.0, kDt, kUMin, kUMax);

    const SimulationResult first =
        ClosedLoopSimulator::run(plant, controller, fixedRequest(10.0, 30));
    const SimulationResult second =
        ClosedLoopSimulator::run(plant, controller, fixedRequest(10.0, 30));

    ASSERT_EQ(first.samples.size(), second.samples.size());
    EXPECT_DOUBLE_EQ(first.samples.front().output,
                     second.samples.front().output);
    EXPECT_DOUBLE_EQ(first.samples.back().output,
                     second.samples.back().output);
    EXPECT_NEAR(first.metrics.iae, second.metrics.iae, 1e-12);
}

TEST(ClosedLoopTest, AggressiveGainsKeepControlWithinActuatorLimits) {
    Model3_9 plant;
    PIDController controller(100.0, 10.0, 0.0, kDt, -100.0, 100.0);

    const SimulationResult result =
        ClosedLoopSimulator::run(plant, controller, fixedRequest(100.0, 20));

    for (const SimulationSample& s : result.samples) {
        EXPECT_LE(std::fabs(s.control), 100.0);
    }
    // Первый шаг гарантированно упирается в верхнюю границу.
    EXPECT_DOUBLE_EQ(result.samples.front().control, 100.0);
}
