#include <cmath>
#include <tuple>

#include <gtest/gtest.h>

#include "diff_eq_3_9.h"
#include "input_signal.h"
#include "linear_model_1_9.h"
#include "nonlinear_model_2_9.h"

class LinearModelTest : public testing::TestWithParam<std::tuple<double, double>> {};

TEST_P(LinearModelTest, StepResponseUsesProvidedInput) {
    const auto [b1, expected] = GetParam();
    LinearModel1_9 model(0.0, 0.0, 0.0, b1);
    EXPECT_DOUBLE_EQ(model.step(1.0), expected);
}

INSTANTIATE_TEST_SUITE_P(
    KnownInputs,
    LinearModelTest,
    testing::Values(std::make_tuple(2.0, 2.0), std::make_tuple(-1.5, -1.5)));

class DiffEqTest : public testing::TestWithParam<std::tuple<double, double, double>> {};

TEST_P(DiffEqTest, EulerStepMatchesExpectedValue) {
    const auto [b, dt, input] = GetParam();
    DiffEq3_9 model(b, dt);
    EXPECT_NEAR(model.step(input), dt * b * std::tanh(input), 1e-12);
}

INSTANTIATE_TEST_SUITE_P(
    EulerCases,
    DiffEqTest,
    testing::Values(
        std::make_tuple(2.0, 0.1, 1.0),
        std::make_tuple(-1.0, 0.25, -0.5),
        std::make_tuple(0.0, 1.0, 3.0)));

TEST(NonlinearModelTest, HandlesPositiveAndNegativeInputs) {
    NonlinearModel2_9 model(0.5, 2.0);
    EXPECT_DOUBLE_EQ(model.step(4.0), 4.0);
    EXPECT_DOUBLE_EQ(model.step(-1.0), 0.0);
}

TEST(ModelResetTest, ClearsModelState) {
    LinearModel1_9 model(0.5, 0.0, 0.0, 1.0);
    model.step(1.0);
    model.reset();
    EXPECT_DOUBLE_EQ(model.step(0.0), 0.0);
}
