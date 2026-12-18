#include <gtest/gtest.h>

#include <cmath>
#include <memory>
#include <stdexcept>
#include <string>

#include "Model.h"
#include "Model1_1.h"
#include "Model2_5.h"
#include "Model3_9.h"
#include "ModelFactory.h"

TEST(ModelFactoryTest, CreatesLinearModelWithDefaultCoefficients) {
    const std::unique_ptr<Model> model = ModelFactory::create("1.1");
    const auto* linear = dynamic_cast<Model1_1*>(model.get());
    ASSERT_NE(linear, nullptr);
    EXPECT_DOUBLE_EQ(linear->a(), 0.8);
    EXPECT_DOUBLE_EQ(linear->b(), 1.0);
    EXPECT_EQ(model->name(), "Model 1.1");
}

TEST(ModelFactoryTest, PassesCoefficientsToModel11) {
    const std::unique_ptr<Model> model = ModelFactory::create("1.1", 0.5, 3.0);
    const auto* linear = dynamic_cast<Model1_1*>(model.get());
    ASSERT_NE(linear, nullptr);
    EXPECT_DOUBLE_EQ(linear->a(), 0.5);
    EXPECT_DOUBLE_EQ(linear->b(), 3.0);
    EXPECT_NEAR(model->step(1.0, 0.1), 3.0, 1e-12);
}

TEST(ModelFactoryTest, CreatesNonlinearModel) {
    const std::unique_ptr<Model> model = ModelFactory::create("2.5", 0.6, 2.0);
    const auto* dryFriction = dynamic_cast<Model2_5*>(model.get());
    ASSERT_NE(dryFriction, nullptr);
    EXPECT_DOUBLE_EQ(dryFriction->a(), 0.6);
    EXPECT_DOUBLE_EQ(dryFriction->b(), 2.0);
    EXPECT_EQ(model->name(), "Model 2.5");
}

TEST(ModelFactoryTest, CreatesDifferentialEquationModel) {
    const std::unique_ptr<Model> model = ModelFactory::create("3.9", 0.8, 2.5);
    const auto* euler = dynamic_cast<Model3_9*>(model.get());
    ASSERT_NE(euler, nullptr);
    EXPECT_DOUBLE_EQ(euler->b(), 2.5);
    EXPECT_NEAR(model->step(1.0, 0.1), 0.25 * std::tanh(1.0), 1e-12);
    EXPECT_EQ(model->name(), "Model 3.9");
}

TEST(ModelFactoryTest, CreatesDistinctObjects) {
    const std::unique_ptr<Model> first = ModelFactory::create("1.1");
    const std::unique_ptr<Model> second = ModelFactory::create("1.1");
    EXPECT_NE(first.get(), second.get());
    first->step(1.0, 0.1);
    EXPECT_NEAR(second->step(1.0, 0.1), 1.0, 1e-12);
    EXPECT_NEAR(first->step(0.0, 0.1), 0.8, 1e-12);
}

TEST(ModelFactoryTest, RejectsUnknownIdentifier) {
    EXPECT_THROW(ModelFactory::create("4.0"), std::invalid_argument);
    EXPECT_THROW(ModelFactory::create(""), std::invalid_argument);
}

TEST(ModelFactoryTest, RejectsWhitespaceAndCaseVariants) {
    EXPECT_THROW(ModelFactory::create(" 1.1"), std::invalid_argument);
    EXPECT_THROW(ModelFactory::create("1.1 "), std::invalid_argument);
}
