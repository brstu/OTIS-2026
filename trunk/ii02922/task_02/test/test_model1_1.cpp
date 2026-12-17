#include <gtest/gtest.h>

#include <cmath>
#include <stdexcept>

#include "Model1_1.h"

namespace {

constexpr double kTol = 1e-12;

}  // namespace

// --- Конструктор и состояние ------------------------------------------------

TEST(Model1_1Test, DefaultCoefficientsMatchDocumentation) {
    const Model1_1 model;
    EXPECT_DOUBLE_EQ(model.a(), 0.8);
    EXPECT_DOUBLE_EQ(model.b(), 1.0);
    EXPECT_DOUBLE_EQ(model.output(), 0.0);
}

TEST(Model1_1Test, CoefficientsCanBeChanged) {
    Model1_1 model;
    model.setA(0.5);
    model.setB(-3.0);
    EXPECT_DOUBLE_EQ(model.a(), 0.5);
    EXPECT_DOUBLE_EQ(model.b(), -3.0);
}

TEST(Model1_1Test, ResetClearsState) {
    Model1_1 model(0.8, 1.0);
    model.step(1.0, 0.1);
    ASSERT_NE(model.output(), 0.0);
    model.reset();
    EXPECT_DOUBLE_EQ(model.output(), 0.0);
}

// --- Точность расчёта шага ---------------------------------------------------

TEST(Model1_1Test, StepResponseMatchesManualCalculation) {
    Model1_1 model(0.8, 1.0);
    // Ручной расчёт: y1=1, y2=1.8, y3=2.44, y4=2.952, y5=3.3616.
    const double expected[] = {1.0, 1.8, 2.44, 2.952, 3.3616};
    for (const double value : expected) {
        EXPECT_NEAR(model.step(1.0, 0.1), value, kTol);
    }
}

TEST(Model1_1Test, DtDoesNotAffectDiscreteRecurrence) {
    Model1_1 first(0.5, 2.0);
    Model1_1 second(0.5, 2.0);
    for (int i = 0; i < 5; ++i) {
        EXPECT_DOUBLE_EQ(first.step(1.0, 0.1), second.step(1.0, 5.0));
    }
}

TEST(Model1_1Test, ZeroInputKeepsZeroState) {
    Model1_1 model(0.8, 1.0);
    for (int i = 0; i < 10; ++i) {
        EXPECT_DOUBLE_EQ(model.step(0.0, 0.1), 0.0);
    }
}

TEST(Model1_1Test, NegativeCoefficientOscillates) {
    Model1_1 model(-0.5, 1.0);
    EXPECT_DOUBLE_EQ(model.step(1.0, 0.1), 1.0);
    EXPECT_DOUBLE_EQ(model.step(0.0, 0.1), -0.5);
    EXPECT_DOUBLE_EQ(model.step(0.0, 0.1), 0.25);
}

// --- Аналитические расширения -----------------------------------------------

TEST(Model1_1Test, AnalyticStepResponseMatchesSimulation) {
    const Model1_1 reference(0.8, 1.0);
    for (int n = 0; n <= 25; ++n) {
        Model1_1 simulated(0.8, 1.0);
        double y = 0.0;
        for (int k = 0; k < n; ++k) {
            y = simulated.step(1.0, 0.1);
        }
        EXPECT_NEAR(y, reference.analyticStepResponse(n, 1.0), 1e-11)
            << "n = " << n;
    }
}

TEST(Model1_1Test, AnalyticResponseSupportsArbitraryAmplitude) {
    const Model1_1 model(0.5, 2.0);
    // y_n = b*u0 * (1 - 0.5^n) / 0.5, при u0 = 2: 4, 6, 7, ...
    EXPECT_DOUBLE_EQ(model.analyticStepResponse(0, 2.0), 0.0);
    EXPECT_DOUBLE_EQ(model.analyticStepResponse(1, 2.0), 4.0);
    EXPECT_DOUBLE_EQ(model.analyticStepResponse(2, 2.0), 6.0);
    EXPECT_DOUBLE_EQ(model.analyticStepResponse(3, 2.0), 7.0);
}

TEST(Model1_1Test, AnalyticResponseHandlesUnitRoot) {
    const Model1_1 model(1.0, 2.0);
    EXPECT_DOUBLE_EQ(model.analyticStepResponse(5, 1.0), 10.0);
}

TEST(Model1_1Test, AnalyticResponseRejectsNegativeStep) {
    const Model1_1 model;
    EXPECT_THROW(model.analyticStepResponse(-1, 1.0), std::invalid_argument);
}

TEST(Model1_1Test, SteadyStateFormula) {
    const Model1_1 model(0.8, 1.0);
    EXPECT_NEAR(model.steadyState(1.0), 5.0, kTol);
    EXPECT_NEAR(model.steadyState(2.0), 10.0, kTol);
    EXPECT_NEAR(model.steadyState(-1.0), -5.0, kTol);
}

TEST(Model1_1Test, UnstableModelHasNoFiniteSteadyState) {
    const Model1_1 model(1.2, 1.0);
    EXPECT_TRUE(std::isnan(model.steadyState(1.0)));
}

TEST(Model1_1Test, SimulationConvergesToSteadyState) {
    Model1_1 model(0.8, 1.0);
    for (int i = 0; i < 200; ++i) {
        model.step(1.0, 0.1);
    }
    EXPECT_NEAR(model.output(), model.steadyState(1.0), 1e-9);
}

// --- Устойчивость -----------------------------------------------------------

TEST(Model1_1Test, DefaultModelIsStable) {
    const Model1_1 model;
    EXPECT_TRUE(model.isStable());
    EXPECT_TRUE(model.hasStabilityAnalysis());
    EXPECT_DOUBLE_EQ(model.characteristicRoot(), 0.8);

    const auto roots = model.characteristicRoots();
    ASSERT_EQ(roots.size(), 1u);
    EXPECT_DOUBLE_EQ(roots[0].real(), 0.8);
    EXPECT_DOUBLE_EQ(roots[0].imag(), 0.0);
}

TEST(Model1_1Test, CoefficientAboveOneIsUnstable) {
    const Model1_1 model(1.2, 1.0);
    EXPECT_FALSE(model.isStable());
}

TEST(Model1_1Test, UnitRootIsBoundaryUnstableCase) {
    const Model1_1 positive(1.0, 1.0);
    const Model1_1 negative(-1.0, 1.0);
    EXPECT_FALSE(positive.isStable());
    EXPECT_FALSE(negative.isStable());
}

// --- Служебные строки -------------------------------------------------------

TEST(Model1_1Test, NameAndEquationAreNotEmpty) {
    const Model1_1 model;
    EXPECT_EQ(model.name(), "Model 1.1");
    EXPECT_FALSE(model.equation().empty());
}
