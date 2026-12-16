/**
 * @file test_pid.cpp
 * @brief Модульные тесты Google Test для PIDController, моделей объекта управления и Simulator.
 * @author Стельмашук А. К. (ii03024)
 * @date 2026
 */

#include <gtest/gtest.h>
#include <cmath>
#include "pid_controller.h"
#include "model11.h"
#include "model28.h"
#include "model36.h"
#include "simulator.h"

/** @brief Проверяет пропорциональную составляющую и неизменность выхода при постоянной ошибке. */
TEST(PIDControllerTest, ProportionalAction) {
    PIDController pid(2.0, 0.0, 0.0, 0.1, -100.0, 100.0);
    double u0 = pid.compute(10.0, 0.0);
    EXPECT_DOUBLE_EQ(u0, 20.0);

    double u1 = pid.compute(10.0, 0.0);
    EXPECT_DOUBLE_EQ(u1, 20.0);
}

/** @brief Проверяет накопление интегральной составляющей при постоянной ошибке регулирования. */
TEST(PIDControllerTest, IntegralAccumulation) {
    PIDController pid(0.0, 5.0, 0.0, 0.2, -100.0, 100.0);
    EXPECT_NEAR(pid.compute(4.0, 0.0), 4.0, 1e-9);
    EXPECT_NEAR(pid.compute(4.0, 0.0), 8.0, 1e-9);
    EXPECT_NEAR(pid.compute(4.0, 0.0), 12.0, 1e-9);
}

/** @brief Проверяет ограничение выходного сигнала верхним и нижним пределами (Anti-windup). */
TEST(PIDControllerTest, SaturationClamping) {
    PIDController pid(10.0, 5.0, 1.0, 0.1, -15.0, 15.0);
    double u_high = pid.compute(50.0, 0.0);
    EXPECT_DOUBLE_EQ(u_high, 15.0);

    pid.reset();
    double u_low = pid.compute(-50.0, 0.0);
    EXPECT_DOUBLE_EQ(u_low, -15.0);
}

/** @brief Проверяет выброс исключения std::invalid_argument при некорректных параметрах. */
TEST(PIDControllerTest, InvalidParametersThrow) {
    EXPECT_THROW(PIDController(1.0, 1.0, 1.0, 0.0), std::invalid_argument);
    EXPECT_THROW(PIDController(1.0, 1.0, 1.0, -0.1), std::invalid_argument);
    EXPECT_THROW(PIDController(1.0, 1.0, 1.0, 0.1, 10.0, -10.0), std::invalid_argument);
}

/** @brief Проверяет очистку состояния регулятора после вызова reset(). */
TEST(PIDControllerTest, ResetClearsState) {
    PIDController pid(1.5, 2.0, 0.5, 0.1);
    pid.compute(25.0, 5.0);
    pid.compute(25.0, 10.0);
    pid.reset();
    EXPECT_DOUBLE_EQ(pid.getLastControl(), 0.0);
}

/** @brief Проверяет пошаговый расчёт и сброс линейной модели Model 1.1. */
TEST(PlantModelsTest, Model11StepAndReset) {
    Model11 m(0.8, 0.2);
    EXPECT_NEAR(m.nextStep(10.0, 0.1), 2.0, 1e-9);
    EXPECT_NEAR(m.nextStep(10.0, 0.1), 3.6, 1e-9);
    m.reset();
    EXPECT_DOUBLE_EQ(m.getOutput(), 0.0);
}

/** @brief Проверяет пошаговый расчёт нелинейной модели Model 2.8. */
TEST(PlantModelsTest, Model28Step) {
    Model28 m(0.5, 0.4, 0.1);
    double y1 = m.nextStep(2.0, 0.1);
    EXPECT_NEAR(y1, 0.8, 1e-9);
    double y2 = m.nextStep(2.0, 0.1);
    EXPECT_NEAR(y2, 0.88, 1e-9);
}

/** @brief Проверяет численное интегрирование дифференциальной модели Model 3.6 методом Эйлера. */
TEST(PlantModelsTest, Model36EulerIntegration) {
    Model36 m(-0.01, 2.0);
    double y1 = m.nextStep(5.0, 0.1);
    EXPECT_NEAR(y1, 1.0, 1e-9);
    double y2 = m.nextStep(5.0, 0.1);
    EXPECT_NEAR(y2, 1.999, 1e-9);
}

/** @brief Проверяет Режим А симуляции на фиксированном числе шагов. */
TEST(SimulatorTest, ModeAFixedSteps) {
    Model11 m(0.85, 0.15);
    PIDController pid(2.5, 4.0, 0.05, 0.1, -200.0, 200.0);
    auto history = Simulator::runFixedSteps(m, pid, 50.0, 60, 0.1);

    ASSERT_EQ(history.size(), 61u);
    EXPECT_NEAR(history.back().output, 50.0, 0.5);
}

/** @brief Проверяет Режим Б симуляции до достижения заданной точности |e| <= epsilon. */
TEST(SimulatorTest, ModeBSteadyStateConvergence) {
    Model11 m(0.85, 0.15);
    PIDController pid(2.5, 4.0, 0.05, 0.1, -200.0, 200.0);
    double eps = 0.05;
    SteadyStateOptions opts{eps, 0.1, 5, 1000, 0.0};
    auto history = Simulator::runUntilSteadyState(m, pid, 40.0, opts);

    ASSERT_FALSE(history.empty());
    EXPECT_LT(history.size(), 1000u);
    EXPECT_LE(std::abs(history.back().error), eps);
}
