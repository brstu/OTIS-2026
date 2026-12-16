/**
 * @file test_plant.cpp
 * @brief Модульные тесты объектов управления (модели 1.10, 2.2, 3.4 из ЛР №1).
 */
#include <gtest/gtest.h>

#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "Model1_10.h"
#include "Plant.h"

namespace {

constexpr double kDt = 0.1;

std::vector<double> feed(IPlant& plant, const std::vector<double>& inputs) {
    std::vector<double> outputs;
    for (double u : inputs) {
        outputs.push_back(plant.step(u));
    }
    return outputs;
}

}  // namespace

// ============================================================================
// Линейная модель 1.10: y(k+1) -> a1*y(k) + b1*u(k) + b2*u(k-2)
// ============================================================================

TEST(LinearPlantTest, StepsMatchHandCalculation) {
    // При a1 0.5, b1 1, b2 0 выходы по тактам: 2, 0.5*2 + 4 -> 5, 2.5 + 0 -> 2.5
    const auto plant = makeLinearPlant(0.5, 1.0, 0.0, kDt);

    EXPECT_DOUBLE_EQ(plant->output(), 0.0);
    const std::vector y = feed(*plant, {2.0, 4.0, 0.0});

    ASSERT_EQ(y.size(), 3u);
    EXPECT_DOUBLE_EQ(y[0], 2.0);
    EXPECT_DOUBLE_EQ(y[1], 5.0);
    EXPECT_DOUBLE_EQ(y[2], 2.5);
}

TEST(LinearPlantTest, InputIsDelayedByTwoSteps) {
    // При a1 0, b1 0, b2 1 выход задерживается на 2 такта: входы 1, 2, 3, 4 дают 0, 0, 1, 2
    const auto plant = makeLinearPlant(0.0, 0.0, 1.0, kDt);
    const std::vector y = feed(*plant, {1.0, 2.0, 3.0, 4.0});

    ASSERT_EQ(y.size(), 4u);
    EXPECT_DOUBLE_EQ(y[0], 0.0);
    EXPECT_DOUBLE_EQ(y[1], 0.0);
    EXPECT_DOUBLE_EQ(y[2], 1.0);
    EXPECT_DOUBLE_EQ(y[3], 2.0);
}

TEST(LinearPlantTest, InitialOutputIsUsed) {
    const auto plant = makeLinearPlant(0.5, 1.0, 0.0, kDt, 8.0);

    EXPECT_DOUBLE_EQ(plant->output(), 8.0);
    EXPECT_DOUBLE_EQ(plant->step(0.0), 4.0);   // свободное движение: 0.5*8
}

TEST(LinearPlantTest, ResetRestoresStateAndInputHistory) {
    const auto plant = makeLinearPlant(0.9, 0.2, 0.8, kDt, 1.0);
    const std::vector inputs = {3.0, 1.0, 4.0, 1.0, 5.0};

    const std::vector first = feed(*plant, inputs);
    plant->reset();

    EXPECT_DOUBLE_EQ(plant->output(), 1.0);
    EXPECT_EQ(feed(*plant, inputs), first);
}

TEST(LinearPlantTest, ZeroInputAndZeroStateStayAtRest) {
    const auto plant = makeLinearPlant(0.9, 0.2, 0.8, kDt);

    for (double y : feed(*plant, std::vector<double>(30, 0.0))) {
        EXPECT_DOUBLE_EQ(y, 0.0);
    }
}

TEST(LinearPlantTest, ConstantInputConvergesToSteadyState) {
    // Установившееся значение: (b1 + b2) * u / (1 - a1) -> (0.02 + 0.08) * 10 / 0.1 -> 10
    const auto plant = makeLinearPlant(0.9, 0.02, 0.08, kDt);
    const std::vector y = feed(*plant, std::vector<double>(400, 10.0));

    EXPECT_NEAR(y.back(), 10.0, 1e-6);
}

TEST(LinearPlantTest, NameComesFromModel) {
    EXPECT_EQ(makeLinearPlant(0.5, 1.0, 0.0, kDt)->name(), "Linear Model 1.10");
}

// ============================================================================
// Нелинейная модель 2.2: насыщение входа
// ============================================================================

TEST(SaturationPlantTest, InputIsClampedByTheModel) {
    // При a 0.8, b 1.5, u в [-2; 2], y0 1: вход 5 ограничивается до 2, выход 0.8 + 3 -> 3.8
    const auto plant = makeSaturationPlant(0.8, 1.5, -2.0, 2.0, kDt, 1.0);

    EXPECT_DOUBLE_EQ(plant->step(5.0), 3.8);
    // При y 3.8, u -4: вход ограничивается до -2, выход 0.8*3.8 - 3 -> 0.04
    EXPECT_NEAR(plant->step(-4.0), 0.04, 1e-12);
}

TEST(SaturationPlantTest, OutputCannotExceedSaturatedSteadyState) {
    // Предельное установившееся значение b*uMax/(1 - a) -> 0.1*100/0.1 -> 100 даже при u 1000
    const auto plant = makeSaturationPlant(0.9, 0.1, 0.0, 100.0, kDt);
    const std::vector y = feed(*plant, std::vector<double>(500, 1000.0));

    EXPECT_NEAR(y.back(), 100.0, 1e-6);
}

TEST(SaturationPlantTest, NameComesFromModel) {
    EXPECT_EQ(makeSaturationPlant(0.5, 1.0, -1.0, 1.0, kDt)->name(), "Nonlinear Model 2.2");
}

// ============================================================================
// Дифференциальная модель 3.4: dy/dt -> -a*y^2 + u (метод Эйлера)
// ============================================================================

TEST(DifferentialPlantTest, InputEntersWithGainDt) {
    // При a 0.5, y0 0, u 10 первый шаг даёт dt*u -> 1
    const auto plant = makeDifferentialPlant(0.5, kDt);

    EXPECT_DOUBLE_EQ(plant->step(10.0), 1.0);
    // При y 1, u 0 второй шаг даёт 1 - 0.1*0.5*1 -> 0.95
    EXPECT_DOUBLE_EQ(plant->step(0.0), 0.95);
}

TEST(DifferentialPlantTest, WithoutInputBehavesLikeLabOneModel) {
    // Свободное движение совпадает с ЛР №1: y - dt*a*y^2 -> 2 - 0.1*0.5*4 -> 1.8
    const auto plant = makeDifferentialPlant(0.5, kDt, 2.0);

    EXPECT_DOUBLE_EQ(plant->step(0.0), 1.8);
}

TEST(DifferentialPlantTest, ConstantInputConvergesToSqrtOfInputOverA) {
    // Равновесие дифференциальной модели sqrt(u/a) -> sqrt(50/0.02) -> 50
    const auto plant = makeDifferentialPlant(0.02, kDt);
    const std::vector y = feed(*plant, std::vector<double>(3000, 50.0));

    EXPECT_NEAR(y.back(), 50.0, 0.05);
}

TEST(DifferentialPlantTest, NameComesFromModel) {
    EXPECT_EQ(makeDifferentialPlant(0.5, kDt)->name(), "Differential Model 3.4");
}

// ============================================================================
// Проверка аргументов
// ============================================================================

TEST(PlantValidationTest, RejectsNullModel) {
    EXPECT_THROW(ModelPlant(nullptr, kDt), std::invalid_argument);
}

TEST(PlantValidationTest, RejectsBadStepAndNonFiniteValues) {
    EXPECT_THROW(ModelPlant(std::make_unique<Model1_10>(0.5, 1.0, 0.0), 0.0), std::invalid_argument);
    EXPECT_THROW(ModelPlant(std::make_unique<Model1_10>(0.5, 1.0, 0.0), -0.1), std::invalid_argument);
    EXPECT_THROW(ModelPlant(std::make_unique<Model1_10>(0.5, 1.0, 0.0), kDt,
                            std::numeric_limits<double>::infinity()),
                 std::invalid_argument);
    EXPECT_THROW(ModelPlant(std::make_unique<Model1_10>(0.5, 1.0, 0.0), kDt, 0.0,
                            std::numeric_limits<double>::quiet_NaN()),
                 std::invalid_argument);
}

TEST(PlantValidationTest, RejectsNonFiniteControlInput) {
    const auto plant = makeLinearPlant(0.5, 1.0, 0.0, kDt);

    EXPECT_THROW(plant->step(std::numeric_limits<double>::quiet_NaN()), std::invalid_argument);
    EXPECT_THROW(plant->step(std::numeric_limits<double>::infinity()), std::invalid_argument);
}