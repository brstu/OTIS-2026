#include <gtest/gtest.h>

#include "stability_analyzer.h"

TEST(StabilityAnalyzerTest, AcceptsStrictlyStableSystem) {
    EXPECT_TRUE(StabilityAnalyzer::isStable(0.2, 0.1, 0.05));
}

TEST(StabilityAnalyzerTest, RejectsRootOnUnitCircle) {
    EXPECT_FALSE(StabilityAnalyzer::isStable(1.0, 0.0, 0.0));
}

TEST(StabilityAnalyzerTest, RejectsDivergingSystem) {
    EXPECT_FALSE(StabilityAnalyzer::isStable(1.5, 0.0, 0.0));
}

TEST(StabilityAnalyzerTest, RejectsLargeConstantCoefficient) {
    EXPECT_FALSE(StabilityAnalyzer::isStable(0.0, 0.0, 1.0));
}
