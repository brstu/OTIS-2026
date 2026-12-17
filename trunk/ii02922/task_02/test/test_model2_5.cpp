#include <gtest/gtest.h>

#include <cmath>

#include "Model2_5.h"

namespace {

constexpr double kTol = 1e-12;

}  // namespace

// --- Статическая нелинейность "сухое трение" --------------------------------

TEST(Model2_5Test, FrictionIsZeroAtOrigin) {
    EXPECT_DOUBLE_EQ(Model2_5::friction(0.0), 0.0);
}

TEST(Model2_5Test, FrictionIsOddFunction) {
    for (const double u : {0.1, 0.5, 1.0, 2.5, 10.0}) {
        EXPECT_DOUBLE_EQ(Model2_5::friction(-u), -Model2_5::friction(u))
            << "u = " << u;
    }
}

TEST(Model2_5Test, FrictionValueAtUnitInput) {
    // f(1) = 1 - e^{-1} = 0.6321205588...
    EXPECT_NEAR(Model2_5::friction(1.0), 1.0 - std::exp(-1.0), kTol);
    EXPECT_NEAR(Model2_5::friction(-1.0), -(1.0 - std::exp(-1.0)), kTol);
}

TEST(Model2_5Test, FrictionIsBoundedByOne) {
    for (const double u : {-1e6, -100.0, -10.0, -1.0, 1.0, 10.0, 100.0, 1e6}) {
        EXPECT_LE(std::fabs(Model2_5::friction(u)), 1.0) << "u = " << u;
    }
}

TEST(Model2_5Test, FrictionSaturatesAtLargeInput) {
    // |f(u)| -> 1 при |u| -> oo; уже при u = 10 отличие < 1e-4.
    EXPECT_GT(Model2_5::friction(10.0), 0.9999);
    EXPECT_LT(Model2_5::friction(10.0), 1.0);
    EXPECT_NEAR(Model2_5::friction(50.0), 1.0, kTol);
    EXPECT_NEAR(Model2_5::friction(-50.0), -1.0, kTol);
}

TEST(Model2_5Test, FrictionIsLinearForSmallInput) {
    const double u = 1e-6;
    EXPECT_NEAR(Model2_5::friction(u) / u, 1.0, 1e-5);
    EXPECT_NEAR(Model2_5::friction(-u) / -u, 1.0, 1e-5);
}

// --- Шаг модели -------------------------------------------------------------

TEST(Model2_5Test, ZeroInputKeepsSystemAtRest) {
    Model2_5 model(0.85, 1.2);
    for (int i = 0; i < 10; ++i) {
        EXPECT_DOUBLE_EQ(model.step(0.0, 0.1), 0.0);
    }
}

TEST(Model2_5Test, FirstStepMatchesHandCalculation) {
    Model2_5 model(0.85, 1.2);
    // y1 = b * (1 - e^{-1}) = 1.2 * 0.6321205588 = 0.75854467...
    EXPECT_NEAR(model.step(1.0, 0.1), 1.2 * (1.0 - std::exp(-1.0)), kTol);
}

TEST(Model2_5Test, NonlinearityViolatesSuperposition) {
    Model2_5 model(0.85, 1.2);
    const double y1 = model.step(1.0, 0.1);

    Model2_5 doubled(0.85, 1.2);
    const double y2 = doubled.step(2.0, 0.1);

    // Для линейной системы было бы y(2u) = 2*y(u); здесь это не так.
    EXPECT_GT(std::fabs(y2 - 2.0 * y1), 1e-3);
}

TEST(Model2_5Test, ResetClearsState) {
    Model2_5 model(0.85, 1.2);
    model.step(1.0, 0.1);
    ASSERT_GT(model.output(), 0.0);
    model.reset();
    EXPECT_DOUBLE_EQ(model.output(), 0.0);
}

TEST(Model2_5Test, NegativeInputProducesNegativeOutput) {
    Model2_5 model(0.85, 1.2);
    EXPECT_LT(model.step(-1.0, 0.1), 0.0);
}

// --- Аналитические расширения -----------------------------------------------

TEST(Model2_5Test, SteadyStateUsesStaticCharacteristic) {
    const Model2_5 model(0.85, 1.2);
    const double expected = 1.2 * (1.0 - std::exp(-1.0)) / (1.0 - 0.85);
    EXPECT_NEAR(model.steadyState(1.0), expected, kTol);
    EXPECT_NEAR(model.steadyState(0.0), 0.0, kTol);
}

TEST(Model2_5Test, UnstableModelHasNoFiniteSteadyState) {
    const Model2_5 model(1.1, 1.2);
    EXPECT_TRUE(std::isnan(model.steadyState(1.0)));
}

TEST(Model2_5Test, SimulationConvergesToSteadyState) {
    Model2_5 model(0.85, 1.2);
    for (int i = 0; i < 500; ++i) {
        model.step(1.0, 0.1);
    }
    EXPECT_NEAR(model.output(), model.steadyState(1.0), 1e-7);
}

TEST(Model2_5Test, LinearizedGainDecreasesWithInput) {
    const Model2_5 model(0.85, 1.2);
    EXPECT_NEAR(model.linearizedGain(0.0), 1.2, kTol);
    EXPECT_NEAR(model.linearizedGain(1.0), 1.2 * std::exp(-1.0), kTol);
    EXPECT_LT(model.linearizedGain(5.0), model.linearizedGain(1.0));
}

// --- Устойчивость -----------------------------------------------------------

TEST(Model2_5Test, StabilityIsDeterminedByLinearization) {
    const Model2_5 stable(0.85, 1.2);
    const Model2_5 boundary(1.0, 1.2);
    const Model2_5 unstable(1.1, 1.2);
    EXPECT_TRUE(stable.isStable());
    EXPECT_FALSE(boundary.isStable());
    EXPECT_FALSE(unstable.isStable());
    EXPECT_DOUBLE_EQ(stable.characteristicRoot(), 0.85);
}

TEST(Model2_5Test, NameAndEquationAreNotEmpty) {
    const Model2_5 model;
    EXPECT_EQ(model.name(), "Model 2.5");
    EXPECT_FALSE(model.equation().empty());
}
