#include <gtest/gtest.h>

#include <string>

#include "Model1_1.h"
#include "Model2_5.h"
#include "Model3_9.h"
#include "StabilityAnalyzer.h"

TEST(StabilityAnalyzerTest, AcceptsCoefficientsInsideUnitCircle) {
    for (const double a : {-0.999, -0.5, 0.0, 0.25, 0.8, 0.999}) {
        EXPECT_TRUE(StabilityAnalyzer::isStableFirstOrder(a)) << "a = " << a;
    }
}

TEST(StabilityAnalyzerTest, RejectsBoundaryAndOutsideCoefficients) {
    for (const double a : {-1.5, -1.0001, -1.0, 1.0, 1.0001, 1.5}) {
        EXPECT_FALSE(StabilityAnalyzer::isStableFirstOrder(a)) << "a = " << a;
    }
}

TEST(StabilityAnalyzerTest, StableVerdictMentionsConvergence) {
    const std::string text = StabilityAnalyzer::verdict(0.8);
    EXPECT_NE(text.find("0.800"), std::string::npos);
    EXPECT_NE(text.find("сходится"), std::string::npos);
    EXPECT_NE(text.find("устойчива"), std::string::npos);
    EXPECT_EQ(text.find("НЕУСТОЙЧИВА"), std::string::npos);
}

TEST(StabilityAnalyzerTest, UnstableVerdictMentionsDivergence) {
    const std::string text = StabilityAnalyzer::verdict(1.2);
    EXPECT_NE(text.find("1.200"), std::string::npos);
    EXPECT_NE(text.find("расходится"), std::string::npos);
    EXPECT_NE(text.find("НЕУСТОЙЧИВА"), std::string::npos);
}

TEST(StabilityAnalyzerTest, VerdictUsesAbsoluteValueOfCoefficient) {
    const std::string text = StabilityAnalyzer::verdict(-1.5);
    EXPECT_NE(text.find("|a| = 1.500"), std::string::npos);
    EXPECT_NE(text.find("НЕУСТОЙЧИВА"), std::string::npos);
}

TEST(StabilityAnalyzerTest, LinearModelAgreesWithAnalyzer) {
    for (const double a : {-1.2, -1.0, -0.4, 0.0, 0.8, 0.999, 1.0, 1.3}) {
        const Model1_1 model(a, 1.0);
        EXPECT_EQ(model.isStable(), StabilityAnalyzer::isStableFirstOrder(a))
            << "a = " << a;
        EXPECT_DOUBLE_EQ(model.characteristicRoot(), a);
    }
}

TEST(StabilityAnalyzerTest, NonlinearModelUsesLinearizedCriterion) {
    for (const double a : {-1.1, -0.5, 0.85, 1.0, 1.1}) {
        const Model2_5 model(a, 1.2);
        EXPECT_EQ(model.isStable(), StabilityAnalyzer::isStableFirstOrder(a))
            << "a = " << a;
    }
}

TEST(StabilityAnalyzerTest, DifferentialModelIsNeutralByOutput) {
    const Model3_9 model(1.0);
    EXPECT_TRUE(model.isStable());
    EXPECT_DOUBLE_EQ(model.characteristicRoot(), 0.0);
}
