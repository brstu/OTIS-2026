#include <gtest/gtest.h>

#include <cmath>

#include "Model3_9.h"

namespace {

constexpr double kTol = 1e-12;

}  // namespace

// --- Шаг интегрирования методом Эйлера --------------------------------------

TEST(Model3_9Test, ZeroInputKeepsOutputConstant) {
    Model3_9 model(1.0);
    for (int i = 0; i < 10; ++i) {
        EXPECT_DOUBLE_EQ(model.step(0.0, 0.1), 0.0);
    }
}

TEST(Model3_9Test, FirstStepMatchesEulerFormula) {
    Model3_9 model(1.0);
    EXPECT_NEAR(model.step(1.0, 0.1), 0.1 * std::tanh(1.0), kTol);
}

TEST(Model3_9Test, EulerMatchesAnalyticSolutionForConstantInput) {
    for (const double u : {-2.0, -0.5, 0.0, 1.0, 5.0}) {
        Model3_9 model(1.7);
        const double dt = 0.05;
        for (int n = 1; n <= 20; ++n) {
            const double y = model.step(u, dt);
            EXPECT_NEAR(y, model.analyticSolution(u, n * dt), 1e-12)
                << "u = " << u << ", n = " << n;
        }
    }
}

TEST(Model3_9Test, ImpulseChangesOutputOnlyOnce) {
    Model3_9 model(1.0);
    const double y1 = model.step(1.0, 0.1);
    EXPECT_NEAR(y1, 0.1 * std::tanh(1.0), kTol);
    for (int i = 0; i < 5; ++i) {
        EXPECT_DOUBLE_EQ(model.step(0.0, 0.1), y1);
    }
}

TEST(Model3_9Test, SaturationLimitsRateOfChange) {
    Model3_9 model(1.0);
    // tanh(u) -> sign(u), поэтому шаг не превышает dt*b по модулю.
    EXPECT_DOUBLE_EQ(model.step(1000.0, 0.1), 0.1);
    EXPECT_DOUBLE_EQ(model.step(-1000.0, 0.1), 0.0);  // вернулись в ноль
}

TEST(Model3_9Test, NegativeInputDecreasesOutput) {
    Model3_9 model(1.0);
    EXPECT_LT(model.step(-1.0, 0.1), 0.0);
}

TEST(Model3_9Test, ResponseIsAntisymmetric) {
    Model3_9 positive(2.0);
    Model3_9 negative(2.0);
    const double yp = positive.step(1.5, 0.1);
    const double yn = negative.step(-1.5, 0.1);
    EXPECT_NEAR(yp + yn, 0.0, kTol);
}

TEST(Model3_9Test, ResetClearsState) {
    Model3_9 model(1.0);
    model.step(1.0, 0.1);
    ASSERT_NE(model.output(), 0.0);
    model.reset();
    EXPECT_DOUBLE_EQ(model.output(), 0.0);
}

TEST(Model3_9Test, NoCharacteristicEquationExists) {
    const Model3_9 model(1.0);
    EXPECT_FALSE(model.hasStabilityAnalysis());
    EXPECT_TRUE(model.isStable());
    EXPECT_TRUE(model.characteristicRoots().empty());
    EXPECT_TRUE(std::isnan(model.steadyState(1.0)));
}

TEST(Model3_9Test, AnalyticSolutionScalesLinearlyWithTime) {
    const Model3_9 model(0.5);
    const double rate = 0.5 * std::tanh(2.0);
    EXPECT_NEAR(model.analyticSolution(2.0, 4.0), rate * 4.0, kTol);
}

TEST(Model3_9Test, CoefficientCanBeChanged) {
    Model3_9 model;
    model.setB(3.0);
    EXPECT_DOUBLE_EQ(model.b(), 3.0);
    EXPECT_NEAR(model.step(1.0, 0.1), 0.3 * std::tanh(1.0), kTol);
}

TEST(Model3_9Test, NameAndEquationAreNotEmpty) {
    const Model3_9 model;
    EXPECT_EQ(model.name(), "Model 3.9");
    EXPECT_FALSE(model.equation().empty());
}
