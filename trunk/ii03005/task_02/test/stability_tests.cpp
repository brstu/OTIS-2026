#include <gtest/gtest.h>

#include <cmath>
#include <complex>
#include <limits>

#include "StabilityAnalyzer.h"

TEST(StabilityAnalyzer, Model18StableForTwoRootsInsideUnitCircle) {
    // z^2 - 0.5z - 0.2 = 0 имеет два действительных корня по модулю меньше 1.
    const auto result = StabilityAnalyzer::analyzeModel18(0.5, 0.2);
    ASSERT_EQ(result.characteristic_roots.size(), 2u);
    EXPECT_TRUE(result.asymptotically_stable) << result.explanation;
}

TEST(StabilityAnalyzer, Model18DetectsUnstableRoot) {
    const auto result = StabilityAnalyzer::analyzeModel18(1.5, 0.2);
    EXPECT_FALSE(result.asymptotically_stable);
}

TEST(StabilityAnalyzer, Model18AcceptsComplexConjugateRootsInsideCircle) {
    // a1=0, a2=-0.25: roots = +/-0.5i.
    const auto result = StabilityAnalyzer::analyzeModel18(0.0, -0.25);
    EXPECT_TRUE(result.asymptotically_stable);
    EXPECT_NEAR(std::abs(result.characteristic_roots.at(0)), 0.5, 1e-12);
}

TEST(StabilityAnalyzer, Model18BoundaryRootIsNotAsymptoticallyStable) {
    // z^2 - z = 0 имеет корень z=1.
    const auto result = StabilityAnalyzer::analyzeModel18(1.0, 0.0);
    EXPECT_FALSE(result.asymptotically_stable);
}

TEST(StabilityAnalyzer, Model18RejectsNonFiniteCoefficients) {
    const auto result = StabilityAnalyzer::analyzeModel18(
        std::numeric_limits<double>::infinity(), 0.0);
    EXPECT_FALSE(result.asymptotically_stable);
}

TEST(StabilityAnalyzer, Model23StableWhenAbsoluteCoefficientBelowOne) {
    EXPECT_TRUE(StabilityAnalyzer::analyzeModel23(0.7).asymptotically_stable);
    EXPECT_TRUE(StabilityAnalyzer::analyzeModel23(-0.7).asymptotically_stable);
}

TEST(StabilityAnalyzer, Model23UnstableWhenAbsoluteCoefficientAboveOne) {
    EXPECT_FALSE(StabilityAnalyzer::analyzeModel23(1.1).asymptotically_stable);
    EXPECT_FALSE(StabilityAnalyzer::analyzeModel23(-1.1).asymptotically_stable);
}

TEST(StabilityAnalyzer, Model23BoundaryIsNotAsymptoticallyStable) {
    EXPECT_FALSE(StabilityAnalyzer::analyzeModel23(1.0).asymptotically_stable);
    EXPECT_FALSE(StabilityAnalyzer::analyzeModel23(-1.0).asymptotically_stable);
}

TEST(StabilityAnalyzer, Model33ChecksEulerDiscretizationPole) {
    EXPECT_TRUE(StabilityAnalyzer::analyzeModel33(1.0, 0.5).asymptotically_stable);
    EXPECT_FALSE(StabilityAnalyzer::analyzeModel33(3.0, 1.0).asymptotically_stable);
}

TEST(StabilityAnalyzer, Model33BoundaryPoleIsNotAsymptoticallyStable) {
    EXPECT_FALSE(StabilityAnalyzer::analyzeModel33(0.0, 1.0).asymptotically_stable);
    EXPECT_FALSE(StabilityAnalyzer::analyzeModel33(2.0, 1.0).asymptotically_stable);
}

TEST(StabilityAnalyzer, RejectsNonFiniteEulerParameters) {
    EXPECT_FALSE(StabilityAnalyzer::analyzeModel33(
        std::numeric_limits<double>::quiet_NaN(), 0.1).asymptotically_stable);
}

TEST(StabilityAnalyzer, UnitCirclePredicateUsesStrictInequality) {
    EXPECT_TRUE(StabilityAnalyzer::isInsideUnitCircle({0.0, 0.5}));
    EXPECT_FALSE(StabilityAnalyzer::isInsideUnitCircle({1.0, 0.0}));
    EXPECT_FALSE(StabilityAnalyzer::isInsideUnitCircle({0.0, 1.0}));
}


TEST(StabilityAnalyzer, Model23RejectsNonFiniteCoefficient) {
    EXPECT_FALSE(StabilityAnalyzer::analyzeModel23(
        std::numeric_limits<double>::infinity()).asymptotically_stable);
}

TEST(StabilityAnalyzer, Model33RejectsOverflowedDiscretePole) {
    EXPECT_FALSE(StabilityAnalyzer::analyzeModel33(
        1e308, -1e308).asymptotically_stable);
}
