// Тесты инвариантов и физического смысла.
#include <gtest/gtest.h>

#include <functional>
#include <memory>
#include <string>

#include "Model.h"
#include "Model1_9.h"
#include "Model2_3.h"
#include "Model3_7.h"
#include "SignalSource.h"
#include "Simulator.h"

// ---------------------------------------------------------------------
// Состояние покоя: u = 0 и y0 = 0  =>  y(k) = 0 при любом k, для каждой модели
// ---------------------------------------------------------------------
struct ModelFactory {
    std::string label;
    std::function<std::unique_ptr<Model>(double /*y0*/)> make;
};

class RestInvariant : public ::testing::TestWithParam<ModelFactory> {};

TEST_P(RestInvariant, ZeroInputAndZeroStateStaysAtZero) {
    auto model = GetParam().make(0.0);
    for (int k = 0; k < 100; ++k) {
        EXPECT_DOUBLE_EQ(model->step(0.0), 0.0) << GetParam().label << ", k = " << k;
    }
}

TEST_P(RestInvariant, ResetReturnsModelToIdenticalTrajectory) {
    auto reference = GetParam().make(0.0);
    auto used = GetParam().make(0.0);

    for (int k = 0; k < 7; ++k) {
        used->step(1.0); // «испортили» состояние
    }
    used->reset(0.0);

    for (int k = 0; k < 20; ++k) {
        EXPECT_DOUBLE_EQ(used->step(0.5), reference->step(0.5)) << GetParam().label << ", k = " << k;
    }
}

INSTANTIATE_TEST_SUITE_P(
    AllModels, RestInvariant,
    ::testing::Values(
        ModelFactory{"Model1_9", [](double y0) { return std::make_unique<Model1_9>(0.4, 0.3, 0.1, 0.5, y0); }},
        ModelFactory{"Model2_3", [](double y0) { return std::make_unique<Model2_3>(0.6, 0.4, 0.2, y0); }},
        ModelFactory{"Model3_7", [](double y0) { return std::make_unique<Model3_7>(0.5, 0.8, 0.1, y0); }}),
    [](const ::testing::TestParamInfo<ModelFactory>& info) { return info.param.label; });

// ---------------------------------------------------------------------
// Зона нечувствительности: вход внутри зоны не выводит систему из покоя
// ---------------------------------------------------------------------
TEST(DeadzoneInvariantTest, SmallConstantInputDoesNotMoveRestingSystem) {
    Model2_3 m(0.6, 0.4, 0.2, 0.0);
    for (int k = 0; k < 50; ++k) {
        EXPECT_DOUBLE_EQ(m.step(0.19), 0.0);
        EXPECT_DOUBLE_EQ(m.step(-0.19), 0.0);
    }
}

// ---------------------------------------------------------------------
// Линейность Model 1.9: отклик на (k*u) равен k * (отклик на u) при y0 = 0
// ---------------------------------------------------------------------
TEST(LinearityInvariantTest, Model19ScalesLinearlyWithInput) {
    BuiltinSignalSource harmonic(SignalType::HARMONIC);

    Model1_9 base(0.4, 0.3, 0.1, 0.5, 0.0);
    const SimulationResult r1 = Simulator::run(base, harmonic, 30);

    Model1_9 scaled(0.4, 0.3, 0.1, 0.5, 0.0);
    for (int k = 0; k < 30; ++k) {
        const double y = scaled.step(3.0 * InputSignal::getSignal(SignalType::HARMONIC, k));
        EXPECT_NEAR(y, 3.0 * r1.y[static_cast<std::size_t>(k)], 1e-12) << "k = " << k;
    }
}

TEST(LinearityInvariantTest, Model19SuperpositionOfTwoInputs) {
    Model1_9 ma(0.4, 0.3, 0.1, 0.5, 0.0);
    Model1_9 mb(0.4, 0.3, 0.1, 0.5, 0.0);
    Model1_9 msum(0.4, 0.3, 0.1, 0.5, 0.0);
    for (int k = 0; k < 30; ++k) {
        const double ua = InputSignal::getSignal(SignalType::STEP, k);
        const double ub = InputSignal::getSignal(SignalType::HARMONIC, k);
        const double ya = ma.step(ua);
        const double yb = mb.step(ub);
        EXPECT_NEAR(msum.step(ua + ub), ya + yb, 1e-12) << "k = " << k;
    }
}

// ---------------------------------------------------------------------
// Модель 2.3 нелинейна: суперпозиция НЕ выполняется (ожидаемое поведение зоны нечувствительности)
// ---------------------------------------------------------------------
TEST(LinearityInvariantTest, Model23IsNotLinear) {
    Model2_3 a(0.6, 0.4, 0.2, 0.0);
    Model2_3 b(0.6, 0.4, 0.2, 0.0);
    Model2_3 sum(0.6, 0.4, 0.2, 0.0);
    const double ya = a.step(0.15);  // внутри зоны -> 0
    const double yb = b.step(0.15);  // внутри зоны -> 0
    const double ys = sum.step(0.30); // вне зоны -> 0.4 * 0.1 = 0.04
    EXPECT_DOUBLE_EQ(ya + yb, 0.0);
    EXPECT_GT(ys, 0.0);
}
