#include <gtest/gtest.h>

#include <memory>
#include <stdexcept>
#include <string>

#include "Model1_1.h"
#include "Model2_5.h"
#include "Model3_9.h"
#include "Models.h"

namespace {

/// Минимальная конкретная модель для проверки реализаций по умолчанию,
/// которые определены в базовом классе Model.
class DummyModel : public Model {
public:
    void reset() override {}
    double step(double, double) override { return 0.0; }
    std::string name() const override { return "Dummy"; }
    std::string equation() const override { return "y = 0"; }
};

}  // namespace

TEST(ModelFactoryTest, CreatesLinearModel) {
    const std::unique_ptr<Model> model = makeModel("1.1", 0.8, 1.0);
    ASSERT_NE(dynamic_cast<Model1_1*>(model.get()), nullptr);
    EXPECT_EQ(model->name(), "Model 1.1");
}

TEST(ModelFactoryTest, CreatesNonlinearDryFrictionModel) {
    const std::unique_ptr<Model> model = makeModel("2.5", 0.85, 1.2);
    ASSERT_NE(dynamic_cast<Model2_5*>(model.get()), nullptr);
    EXPECT_EQ(model->name(), "Model 2.5");
}

TEST(ModelFactoryTest, CreatesDifferentialEquationModel) {
    const std::unique_ptr<Model> model = makeModel("3.9", 0.0, 2.0);
    ASSERT_NE(dynamic_cast<Model3_9*>(model.get()), nullptr);
    EXPECT_EQ(model->name(), "Model 3.9");
    EXPECT_DOUBLE_EQ(static_cast<Model3_9*>(model.get())->b(), 2.0);
}

TEST(ModelFactoryTest, RejectsUnknownIdentifier) {
    EXPECT_THROW(makeModel("4.2", 0.8, 1.0), std::invalid_argument);
    EXPECT_THROW(makeModel("", 0.8, 1.0), std::invalid_argument);
}

TEST(ModelFactoryTest, ListsAllVariantModels) {
    const std::vector<std::string> ids = availableModels();
    ASSERT_EQ(ids.size(), 3u);
    EXPECT_EQ(ids[0], "1.1");
    EXPECT_EQ(ids[1], "2.5");
    EXPECT_EQ(ids[2], "3.9");
}

TEST(ModelInterfaceTest, DefaultImplementationsAreSafe) {
    DummyModel model;
    EXPECT_TRUE(model.isStable());
    EXPECT_DOUBLE_EQ(model.characteristicRoot(), 0.0);
    EXPECT_TRUE(model.characteristicRoots().empty());
    EXPECT_FALSE(model.hasStabilityAnalysis());
    EXPECT_DOUBLE_EQ(model.output(), 0.0);
    EXPECT_DOUBLE_EQ(model.steadyState(5.0), 0.0);
}
