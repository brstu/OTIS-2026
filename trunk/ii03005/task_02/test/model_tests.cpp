#include <gtest/gtest.h>

#include <array>
#include <cmath>
#include <tuple>

#include "Model1_8.h"
#include "Model2_3.h"
#include "Model3_3.h"

class Model18StepTest : public ::testing::TestWithParam<std::tuple<double, double, double, double>> {};

TEST_P(Model18StepTest, CalculatesExpectedFirstStep) {
    const auto [a1, a2, b1, input] = GetParam();
    Model1_8 model(a1, a2, b1, 0.0, 0.0);
    const double expected = b1 * input;
    EXPECT_NEAR(model.step(input), expected, 1e-12);
}
INSTANTIATE_TEST_SUITE_P(VariousInputs, Model18StepTest,
    ::testing::Values(
        std::make_tuple(0.5, 0.2, 0.4, 1.0),
        std::make_tuple(-0.2, 0.1, 0.7, 2.0),
        std::make_tuple(0.0, 0.0, -0.5, -2.0),
        std::make_tuple(0.8, -0.1, 0.25, 4.0)
    ));

TEST(Model18, UsesPreviousOutputAndInput) {
    Model1_8 model(0.5, 0.2, 0.4, 0.1);
    EXPECT_NEAR(model.step(1.0), 0.4, 1e-12);
    EXPECT_NEAR(model.step(2.0), 0.5 * 0.4 + 0.4 * 2.0 + 0.1 * 1.0, 1e-12);
}

TEST(Model18, ResetClearsHistory) {
    Model1_8 model(0.5, 0.2, 0.4, 0.1);
    model.step(3.0);
    model.reset(2.0);
    EXPECT_DOUBLE_EQ(model.currentState(), 2.0);
    EXPECT_NEAR(model.step(0.0), 1.4, 1e-12);
}

TEST(Model23, DeadZoneBoundaryAndInteriorAreZero) {
    Model2_3 model(0.5, 2.0, 0.25);
    EXPECT_DOUBLE_EQ(model.step(0.25), 0.0);
    EXPECT_DOUBLE_EQ(model.step(-0.25), 0.0);
    EXPECT_DOUBLE_EQ(model.step(0.0), 0.0);
}

TEST(Model23, OutsideDeadZoneProducesExpectedOutput) {
    // Проверяем оба знака на независимых начальных состояниях:
    // второй вызов на том же объекте учитывал бы предыдущее состояние y[k-1].
    Model2_3 positive_model(0.5, 2.0, 0.25);
    Model2_3 negative_model(0.5, 2.0, 0.25);
    EXPECT_NEAR(positive_model.step(0.75), 1.0, 1e-12);
    EXPECT_NEAR(negative_model.step(-0.75), -1.0, 1e-12);
}

TEST(Model23, ZeroInputAndZeroStateRemainAtRest) {
    Model2_3 model(0.8, 1.4, 0.2, 0.0);
    for (int i = 0; i < 20; ++i) EXPECT_DOUBLE_EQ(model.step(0.0), 0.0);
}

TEST(Model3, EulerStepMatchesFormula) {
    Model3_3 model(0.5, 0.8, 0.1, 2.0);
    // y1 = y0 + (-a*y0 + b*u)*dt = 2 + (-1 + 0.8)*0.1
    EXPECT_NEAR(model.step(1.0), 1.98, 1e-12);
}

TEST(Model3, ZeroInputAndZeroStateRemainAtRest) {
    Model3_3 model(0.5, 0.8, 0.1);
    for (int i = 0; i < 20; ++i) EXPECT_DOUBLE_EQ(model.step(0.0), 0.0);
}

class EulerStepParameterizedTest : public ::testing::TestWithParam<std::tuple<double, double, double, double>> {};

TEST_P(EulerStepParameterizedTest, CalculatesOneIntegrationStep) {
    const auto [a, b, dt, input] = GetParam();
    Model3_3 model(a, b, dt, 1.5);
    const double expected = 1.5 + (-a * 1.5 + b * input) * dt;
    EXPECT_NEAR(model.step(input), expected, 1e-12);
}
INSTANTIATE_TEST_SUITE_P(SeveralEulerConfigurations, EulerStepParameterizedTest,
    ::testing::Values(
        std::make_tuple(0.5, 0.8, 0.1, 0.0),
        std::make_tuple(1.0, 2.0, 0.05, 1.0),
        std::make_tuple(0.2, -0.5, 0.2, -2.0),
        std::make_tuple(2.0, 1.0, 0.1, 3.0)
    ));
