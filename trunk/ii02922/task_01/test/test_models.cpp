#include <gtest/gtest.h>

#include <cmath>
#include <memory>
#include <string>

#include "Model.h"
#include "Model1_1.h"
#include "Model2_5.h"
#include "Model3_9.h"

namespace {

double firstStep2_5(double b, double u) {
    if (u == 0.0) {
        return 0.0;
    }
    return b * std::copysign(1.0, u) * (1.0 - std::exp(-std::fabs(u)));
}

}  // namespace

// ======================= Model 1.1 ========================================

TEST(Model11Test, DefaultsMatchVariantEleven) {
    const Model1_1 model;
    EXPECT_DOUBLE_EQ(model.a(), 0.8);
    EXPECT_DOUBLE_EQ(model.b(), 1.0);
    EXPECT_DOUBLE_EQ(model.characteristicRoot(), 0.8);
    EXPECT_TRUE(model.isStable());
    EXPECT_EQ(model.name(), "Model 1.1");
    EXPECT_FALSE(model.equation().empty());
}

TEST(Model11Test, StepRecurrenceMatchesManualSequence) {
    Model1_1 model(0.8, 1.0);
    const double expected[] = {1.0, 1.8, 2.44, 2.952, 3.3616};
    for (const double value : expected) {
        EXPECT_NEAR(model.step(1.0, 0.1), value, 1e-12);
    }
}

TEST(Model11Test, DtDoesNotInfluenceDiscreteRecurrence) {
    Model1_1 first(0.5, 2.0);
    Model1_1 second(0.5, 2.0);
    for (int i = 0; i < 6; ++i) {
        EXPECT_DOUBLE_EQ(first.step(1.0, 0.01), second.step(1.0, 7.5));
    }
}

TEST(Model11Test, ZeroInputKeepsOutputAtZero) {
    Model1_1 model(0.8, 1.0);
    for (int i = 0; i < 10; ++i) {
        EXPECT_DOUBLE_EQ(model.step(0.0, 0.1), 0.0);
    }
}

TEST(Model11Test, ResetRestoresInitialState) {
    Model1_1 model(0.8, 1.0);
    model.step(1.0, 0.1);
    model.step(1.0, 0.1);
    model.reset();
    EXPECT_DOUBLE_EQ(model.step(1.0, 0.1), 1.0);
}

TEST(Model11Test, CustomCoefficientsAreUsed) {
    Model1_1 model(0.5, 2.0);
    EXPECT_DOUBLE_EQ(model.a(), 0.5);
    EXPECT_DOUBLE_EQ(model.b(), 2.0);
    EXPECT_DOUBLE_EQ(model.step(1.0, 0.1), 2.0);
    EXPECT_DOUBLE_EQ(model.step(0.0, 0.1), 1.0);
    EXPECT_DOUBLE_EQ(model.step(0.0, 0.1), 0.5);
}

TEST(Model11Test, NegativeCoefficientOscillates) {
    Model1_1 model(-0.5, 1.0);
    EXPECT_DOUBLE_EQ(model.step(1.0, 0.1), 1.0);
    EXPECT_DOUBLE_EQ(model.step(0.0, 0.1), -0.5);
    EXPECT_DOUBLE_EQ(model.step(0.0, 0.1), 0.25);
}

TEST(Model11Test, StableSimulationConvergesToFive) {
    Model1_1 model(0.8, 1.0);
    double output = 0.0;
    for (int i = 0; i < 200; ++i) {
        output = model.step(1.0, 0.1);
    }
    EXPECT_NEAR(output, 5.0, 1e-9);
}

TEST(Model11Test, StabilityConditionUsesUnitCircle) {
    EXPECT_TRUE(Model1_1(0.999, 1.0).isStable());
    EXPECT_TRUE(Model1_1(-0.999, 1.0).isStable());
    EXPECT_FALSE(Model1_1(1.0, 1.0).isStable());
    EXPECT_FALSE(Model1_1(-1.0, 1.0).isStable());
    EXPECT_FALSE(Model1_1(1.2, 1.0).isStable());
    EXPECT_FALSE(Model1_1(-1.2, 1.0).isStable());
}

TEST(Model11Test, RootAndTextMetadataFollowCoefficients) {
    const Model1_1 model(-0.25, 4.0);
    EXPECT_DOUBLE_EQ(model.characteristicRoot(), -0.25);
    EXPECT_EQ(model.name(), "Model 1.1");
    EXPECT_NE(model.equation().find("a*y[t]"), std::string::npos);
}

TEST(Model11Test, WorksThroughAbstractModelInterface) {
    std::unique_ptr<Model> model = std::make_unique<Model1_1>(0.8, 1.0);
    EXPECT_EQ(model->name(), "Model 1.1");
    EXPECT_NEAR(model->step(1.0, 0.1), 1.0, 1e-12);
    EXPECT_NEAR(model->step(1.0, 0.1), 1.8, 1e-12);
    model->reset();
    EXPECT_NEAR(model->step(0.0, 0.1), 0.0, 1e-12);
}

// ======================= Model 2.5 ========================================

TEST(Model25Test, DefaultsMatchVariantEleven) {
    const Model2_5 model;
    EXPECT_DOUBLE_EQ(model.a(), 0.85);
    EXPECT_DOUBLE_EQ(model.b(), 1.2);
    EXPECT_DOUBLE_EQ(model.characteristicRoot(), 0.85);
    EXPECT_TRUE(model.isStable());
    EXPECT_EQ(model.name(), "Model 2.5");
    EXPECT_FALSE(model.equation().empty());
}

TEST(Model25Test, ZeroInputKeepsSystemAtRest) {
    Model2_5 model(0.85, 1.2);
    for (int i = 0; i < 10; ++i) {
        EXPECT_DOUBLE_EQ(model.step(0.0, 0.1), 0.0);
    }
}

TEST(Model25Test, FirstStepMatchesDryFrictionFormula) {
    Model2_5 model(0.85, 1.2);
    EXPECT_NEAR(model.step(1.0, 0.1), 1.2 * (1.0 - std::exp(-1.0)), 1e-12);
}

TEST(Model25Test, StepSequenceMatchesRecurrence) {
    Model2_5 model(0.85, 1.2);
    double expected = 0.0;
    const double inputs[] = {1.0, 0.5, -0.25, 2.0, 0.0};
    for (const double u : inputs) {
        expected = 0.85 * expected + firstStep2_5(1.2, u);
        EXPECT_NEAR(model.step(u, 0.1), expected, 1e-12);
    }
}

TEST(Model25Test, NegativeInputGivesNegativeOutput) {
    Model2_5 model(0.85, 1.2);
    EXPECT_LT(model.step(-1.0, 0.1), 0.0);
}

TEST(Model25Test, FirstStepIsOddWithRespectToInput) {
    Model2_5 positive(0.85, 1.2);
    Model2_5 negative(0.85, 1.2);
    EXPECT_NEAR(positive.step(1.5, 0.1) + negative.step(-1.5, 0.1), 0.0,
                1e-12);
}

TEST(Model25Test, DryFrictionViolatesSuperposition) {
    Model2_5 single(0.85, 1.2);
    Model2_5 doubled(0.85, 1.2);
    const double y1 = single.step(1.0, 0.1);
    const double y2 = doubled.step(2.0, 0.1);
    EXPECT_GT(std::fabs(y2 - 2.0 * y1), 1e-3);
}

TEST(Model25Test, DtDoesNotInfluenceDiscreteRecurrence) {
    Model2_5 first(0.85, 1.2);
    Model2_5 second(0.85, 1.2);
    for (int i = 0; i < 6; ++i) {
        EXPECT_DOUBLE_EQ(first.step(0.7, 0.01), second.step(0.7, 4.0));
    }
}

TEST(Model25Test, ResetRestoresInitialState) {
    Model2_5 model(0.85, 1.2);
    model.step(1.0, 0.1);
    model.step(1.0, 0.1);
    model.reset();
    EXPECT_NEAR(model.step(1.0, 0.1), firstStep2_5(1.2, 1.0), 1e-12);
}

TEST(Model25Test, LargeInputSaturatesCharacteristic) {
    Model2_5 model(0.85, 1.2);
    EXPECT_NEAR(model.step(50.0, 0.1), 1.2, 1e-12);
    Model2_5 negative(0.85, 1.2);
    EXPECT_NEAR(negative.step(-50.0, 0.1), -1.2, 1e-12);
}

TEST(Model25Test, SmallInputIsCloseToLinearGain) {
    const double u = 1e-6;
    Model2_5 model(0.85, 1.2);
    EXPECT_NEAR(model.step(u, 0.1) / u, 1.2, 1e-5);
}

TEST(Model25Test, StableSimulationConvergesToSteadyState) {
    Model2_5 model(0.85, 1.2);
    double output = 0.0;
    for (int i = 0; i < 500; ++i) {
        output = model.step(1.0, 0.1);
    }
    const double expected =
        1.2 * (1.0 - std::exp(-1.0)) / (1.0 - 0.85);
    EXPECT_NEAR(output, expected, 1e-7);
}

TEST(Model25Test, LinearizedStabilityUsesCoefficientA) {
    EXPECT_TRUE(Model2_5(0.999, 1.2).isStable());
    EXPECT_TRUE(Model2_5(-0.999, 1.2).isStable());
    EXPECT_FALSE(Model2_5(1.0, 1.2).isStable());
    EXPECT_FALSE(Model2_5(-1.0, 1.2).isStable());
    EXPECT_FALSE(Model2_5(1.1, 1.2).isStable());
}

TEST(Model25Test, MetadataAndRootMatchVariant) {
    const Model2_5 model(-0.4, 3.0);
    EXPECT_DOUBLE_EQ(model.characteristicRoot(), -0.4);
    EXPECT_EQ(model.name(), "Model 2.5");
    EXPECT_NE(model.equation().find("exp(-|u[t]|)"), std::string::npos);
}

TEST(Model25Test, WorksThroughAbstractModelInterface) {
    std::unique_ptr<Model> model = std::make_unique<Model2_5>(0.85, 1.2);
    EXPECT_EQ(model->name(), "Model 2.5");
    EXPECT_NEAR(model->step(1.0, 0.1), 1.2 * (1.0 - std::exp(-1.0)),
                1e-12);
    model->step(1.0, 0.1);
    model->reset();
    EXPECT_NEAR(model->step(1.0, 0.1), 1.2 * (1.0 - std::exp(-1.0)),
                1e-12);
}

// ======================= Model 3.9 ========================================

TEST(Model39Test, DefaultsMatchVariantEleven) {
    const Model3_9 model;
    EXPECT_DOUBLE_EQ(model.b(), 1.0);
    EXPECT_TRUE(model.isStable());
    EXPECT_DOUBLE_EQ(model.characteristicRoot(), 0.0);
    EXPECT_EQ(model.name(), "Model 3.9");
    EXPECT_FALSE(model.equation().empty());
}

TEST(Model39Test, ZeroInputHoldsOutputConstant) {
    Model3_9 model(1.0);
    for (int i = 0; i < 10; ++i) {
        EXPECT_DOUBLE_EQ(model.step(0.0, 0.1), 0.0);
    }
}

TEST(Model39Test, FirstStepMatchesEulerFormula) {
    Model3_9 model(1.0);
    EXPECT_NEAR(model.step(1.0, 0.1), 0.1 * std::tanh(1.0), 1e-12);
}

TEST(Model39Test, EulerMatchesExactSolutionForConstantInput) {
    for (const double u : {-2.0, -0.5, 0.0, 0.5, 1.0, 5.0}) {
        const double b = 1.7;
        const double dt = 0.05;
        Model3_9 model(b);
        for (int n = 1; n <= 20; ++n) {
            const double expected =
                static_cast<double>(n) * dt * b * std::tanh(u);
            EXPECT_NEAR(model.step(u, dt), expected, 1e-12)
                << "u = " << u << ", n = " << n;
        }
    }
}

TEST(Model39Test, ImpulseChangesOutputOnlyOnce) {
    Model3_9 model(1.0);
    const double afterImpulse = model.step(1.0, 0.1);
    EXPECT_NEAR(afterImpulse, 0.1 * std::tanh(1.0), 1e-12);
    for (int i = 0; i < 6; ++i) {
        EXPECT_DOUBLE_EQ(model.step(0.0, 0.1), afterImpulse);
    }
}

TEST(Model39Test, SaturationLimitsRateOfChange) {
    Model3_9 positive(1.0);
    EXPECT_NEAR(positive.step(1000.0, 0.1), 0.1, 1e-12);
    Model3_9 negative(1.0);
    EXPECT_NEAR(negative.step(-1000.0, 0.1), -0.1, 1e-12);
}

TEST(Model39Test, NegativeInputDecreasesOutput) {
    Model3_9 model(1.0);
    EXPECT_LT(model.step(-1.0, 0.1), 0.0);
}

TEST(Model39Test, ResponseIsAntisymmetric) {
    Model3_9 positive(2.0);
    Model3_9 negative(2.0);
    const double yp = positive.step(1.5, 0.1);
    const double yn = negative.step(-1.5, 0.1);
    EXPECT_NEAR(yp + yn, 0.0, 1e-12);
}

TEST(Model39Test, CustomCoefficientScalesRate) {
    Model3_9 model(3.0);
    EXPECT_DOUBLE_EQ(model.b(), 3.0);
    EXPECT_NEAR(model.step(1.0, 0.1), 0.3 * std::tanh(1.0), 1e-12);
}

TEST(Model39Test, ResetRestoresInitialState) {
    Model3_9 model(1.0);
    model.step(1.0, 0.1);
    model.step(1.0, 0.1);
    model.reset();
    EXPECT_DOUBLE_EQ(model.step(1.0, 0.1), 0.1 * std::tanh(1.0));
}

TEST(Model39Test, AlwaysReportsNeutralStability) {
    for (const double b : {-2.0, 0.0, 1.0, 5.0}) {
        const Model3_9 model(b);
        EXPECT_TRUE(model.isStable()) << "b = " << b;
    }
    Model3_9 model(1.0);
    model.step(1.0, 0.1);
    model.reset();
    EXPECT_DOUBLE_EQ(model.step(0.0, 0.1), 0.0);
}

TEST(Model39Test, EquationMentionsTanhAndEulerStep) {
    const Model3_9 model;
    EXPECT_NE(model.equation().find("tanh"), std::string::npos);
    EXPECT_NE(model.equation().find("dt"), std::string::npos);
}

TEST(Model39Test, WorksThroughAbstractModelInterface) {
    std::unique_ptr<Model> model = std::make_unique<Model3_9>(1.0);
    EXPECT_EQ(model->name(), "Model 3.9");
    EXPECT_NEAR(model->step(1.0, 0.1), 0.1 * std::tanh(1.0), 1e-12);
    EXPECT_TRUE(model->isStable());
}
