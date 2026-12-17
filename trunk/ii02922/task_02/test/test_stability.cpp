#include <gtest/gtest.h>

#include <cmath>
#include <complex>
#include <string>

#include "Model1_1.h"
#include "Model2_5.h"
#include "Model3_9.h"
#include "StabilityAnalyzer.h"

// --- Проверка единичной окружности ------------------------------------------

TEST(StabilityAnalyzerTest, ChecksUnitCircle) {
    EXPECT_TRUE(StabilityAnalyzer::isInsideUnitCircle(0.0));
    EXPECT_TRUE(StabilityAnalyzer::isInsideUnitCircle(0.999));
    EXPECT_TRUE(StabilityAnalyzer::isInsideUnitCircle(-0.5));
    EXPECT_FALSE(StabilityAnalyzer::isInsideUnitCircle(1.0));
    EXPECT_FALSE(StabilityAnalyzer::isInsideUnitCircle(-1.0));
    EXPECT_FALSE(StabilityAnalyzer::isInsideUnitCircle(1.0001));
    EXPECT_FALSE(StabilityAnalyzer::isInsideUnitCircle(2.0));
}

TEST(StabilityAnalyzerTest, FirstOrderStabilityBoundaries) {
    for (const double a : {-0.999, -0.5, 0.0, 0.5, 0.999}) {
        EXPECT_TRUE(StabilityAnalyzer::isStableFirstOrder(a)) << "a = " << a;
    }
    for (const double a : {-1.0001, -1.0, 1.0, 1.0001, 2.0}) {
        EXPECT_FALSE(StabilityAnalyzer::isStableFirstOrder(a)) << "a = " << a;
    }
}

TEST(StabilityAnalyzerTest, VerdictTextMentionsStability) {
    const std::string stable = StabilityAnalyzer::verdict(0.8);
    const std::string unstable = StabilityAnalyzer::verdict(1.2);
    EXPECT_NE(stable.find("устойчива"), std::string::npos);
    EXPECT_NE(unstable.find("НЕУСТОЙЧИВА"), std::string::npos);
    EXPECT_NE(stable.find("0.800"), std::string::npos);
}

// --- Анализ моделей первого порядка ----------------------------------------

TEST(StabilityAnalyzerTest, AnalyzeFirstOrderStableCase) {
    const StabilityReport report = StabilityAnalyzer::analyzeFirstOrder(0.8);
    EXPECT_TRUE(report.applicable);
    EXPECT_TRUE(report.stable);
    ASSERT_EQ(report.roots.size(), 1u);
    EXPECT_DOUBLE_EQ(report.roots[0].real(), 0.8);
    EXPECT_DOUBLE_EQ(report.roots[0].imag(), 0.0);
    EXPECT_NEAR(report.maxMagnitude, 0.8, 1e-12);
    EXPECT_NEAR(report.margin, 0.2, 1e-12);
    EXPECT_FALSE(report.hasWarning());
    EXPECT_NE(report.verdict.find("устойчива"), std::string::npos);
}

TEST(StabilityAnalyzerTest, AnalyzeFirstOrderUnstableCase) {
    const StabilityReport report = StabilityAnalyzer::analyzeFirstOrder(1.2);
    EXPECT_TRUE(report.applicable);
    EXPECT_FALSE(report.stable);
    EXPECT_NEAR(report.maxMagnitude, 1.2, 1e-12);
    EXPECT_NEAR(report.margin, -0.2, 1e-12);
    EXPECT_TRUE(report.hasWarning());
    EXPECT_NE(report.warning.find("РАСХОДИТСЯ"), std::string::npos);
    EXPECT_NE(report.verdict.find("НЕУСТОЙЧИВА"), std::string::npos);
}

TEST(StabilityAnalyzerTest, BoundaryRootIsNotStable) {
    const StabilityReport positive = StabilityAnalyzer::analyzeFirstOrder(1.0);
    const StabilityReport negative = StabilityAnalyzer::analyzeFirstOrder(-1.0);
    EXPECT_FALSE(positive.stable);
    EXPECT_FALSE(negative.stable);
}

// --- Критерий Джури и корни моделей второго порядка -------------------------

TEST(StabilityAnalyzerTest, SecondOrderJuryCriterion) {
    EXPECT_TRUE(StabilityAnalyzer::isStableSecondOrder(-0.2, 0.5));
    EXPECT_TRUE(StabilityAnalyzer::isStableSecondOrder(0.0, 0.0));
    EXPECT_FALSE(StabilityAnalyzer::isStableSecondOrder(0.0, 1.0));
    EXPECT_FALSE(StabilityAnalyzer::isStableSecondOrder(0.0, 1.1));
    EXPECT_FALSE(StabilityAnalyzer::isStableSecondOrder(2.1, 0.5));
    EXPECT_FALSE(StabilityAnalyzer::isStableSecondOrder(-2.1, 0.5));
}

TEST(StabilityAnalyzerTest, SecondOrderRealRoots) {
    const auto roots = StabilityAnalyzer::secondOrderRoots(-0.5, 0.06);
    ASSERT_EQ(roots.size(), 2u);
    EXPECT_NEAR(roots[0].real(), 0.3, 1e-12);
    EXPECT_NEAR(roots[0].imag(), 0.0, 1e-12);
    EXPECT_NEAR(roots[1].real(), 0.2, 1e-12);
    EXPECT_NEAR(roots[1].imag(), 0.0, 1e-12);
}

TEST(StabilityAnalyzerTest, SecondOrderComplexRoots) {
    // z^2 + z + 0.5 = 0: корни (-1 +/- i)/2, модуль sqrt(0.5).
    const auto roots = StabilityAnalyzer::secondOrderRoots(1.0, 0.5);
    ASSERT_EQ(roots.size(), 2u);
    EXPECT_NEAR(std::abs(roots[0]), std::sqrt(0.5), 1e-12);
    EXPECT_NEAR(std::abs(roots[1]), std::sqrt(0.5), 1e-12);
    EXPECT_GT(std::fabs(roots[0].imag()), 0.1);
}

TEST(StabilityAnalyzerTest, JuryCriterionMatchesRootCriterion) {
    for (int ip = -8; ip <= 8; ++ip) {
        for (int iq = -8; iq <= 8; ++iq) {
            const double p = ip * 0.25;
            const double q = iq * 0.25;
            const bool jury = StabilityAnalyzer::isStableSecondOrder(p, q);
            const bool roots =
                StabilityAnalyzer::analyzeSecondOrder(p, q).stable;
            EXPECT_EQ(jury, roots) << "p = " << p << ", q = " << q;
        }
    }
}

// --- Работа с произвольным набором корней -----------------------------------

TEST(StabilityAnalyzerTest, EmptyRootSetIsStable) {
    const StabilityReport report = StabilityAnalyzer::analyzeRoots({});
    EXPECT_TRUE(report.stable);
    EXPECT_DOUBLE_EQ(report.maxMagnitude, 0.0);
    EXPECT_DOUBLE_EQ(report.margin, 1.0);
    EXPECT_FALSE(report.hasWarning());
}

TEST(StabilityAnalyzerTest, RootOnBoundaryMakesSystemUnstable) {
    const StabilityReport report = StabilityAnalyzer::analyzeRoots(
        {std::complex<double>(0.0, 1.0)});
    EXPECT_FALSE(report.stable);
    EXPECT_NEAR(report.maxMagnitude, 1.0, 1e-12);
}

// --- Отчёт и интеграция с моделями -----------------------------------------

TEST(StabilityAnalyzerTest, FormatReportContainsRootsAndVerdict) {
    const std::string text = StabilityAnalyzer::formatReport(
        StabilityAnalyzer::analyzeFirstOrder(0.8), "Model 1.1");
    EXPECT_NE(text.find("Model 1.1"), std::string::npos);
    EXPECT_NE(text.find("z1"), std::string::npos);
    EXPECT_NE(text.find("|z1|"), std::string::npos);
    EXPECT_NE(text.find("Запас устойчивости"), std::string::npos);
    EXPECT_NE(text.find("Вердикт"), std::string::npos);
    EXPECT_NE(text.find("устойчива"), std::string::npos);
}

TEST(StabilityAnalyzerTest, FormatReportPrintsComplexRoots) {
    const std::string text = StabilityAnalyzer::formatReport(
        StabilityAnalyzer::analyzeSecondOrder(1.0, 0.5), "Model 2.0");
    EXPECT_NE(text.find("i)"), std::string::npos);
    EXPECT_NE(text.find(", z2"), std::string::npos);
}

TEST(StabilityAnalyzerTest, FormatReportHandlesEmptyRootSet) {
    const std::string text = StabilityAnalyzer::formatReport(
        StabilityAnalyzer::analyzeRoots({}), "Empty");
    EXPECT_NE(text.find("нет корней"), std::string::npos);
}

TEST(StabilityAnalyzerTest, FormatReportHandlesNotApplicableModel) {
    const Model3_9 model(1.0);
    const std::string text = StabilityAnalyzer::formatReport(
        StabilityAnalyzer::analyzeModel(model), "Model 3.9");
    EXPECT_NE(text.find("не применим"), std::string::npos);
    EXPECT_EQ(text.find("Корни"), std::string::npos);
}

TEST(StabilityAnalyzerTest, FormatReportIncludesWarningForUnstableModel) {
    const std::string text = StabilityAnalyzer::formatReport(
        StabilityAnalyzer::analyzeFirstOrder(1.2), "Model 1.1");
    EXPECT_NE(text.find("РАСХОДИТСЯ"), std::string::npos);
}

TEST(StabilityAnalyzerTest, Model1_1ReportFollowsCoefficient) {
    const Model1_1 stable(0.8, 1.0);
    const Model1_1 unstable(1.2, 1.0);
    EXPECT_TRUE(StabilityAnalyzer::analyzeModel(stable).stable);
    EXPECT_FALSE(StabilityAnalyzer::analyzeModel(unstable).stable);
    EXPECT_TRUE(StabilityAnalyzer::analyzeModel(unstable).hasWarning());
}

TEST(StabilityAnalyzerTest, Model2_5ReportUsesLinearization) {
    const Model2_5 stable(0.85, 1.2);
    const Model2_5 unstable(1.1, 1.2);
    EXPECT_TRUE(StabilityAnalyzer::analyzeModel(stable).stable);
    EXPECT_FALSE(StabilityAnalyzer::analyzeModel(unstable).stable);
}

TEST(StabilityAnalyzerTest, Model3_9ReportIsNotApplicable) {
    const Model3_9 model(1.0);
    const StabilityReport report = StabilityAnalyzer::analyzeModel(model);
    EXPECT_FALSE(report.applicable);
    EXPECT_TRUE(report.stable);
    EXPECT_FALSE(report.hasWarning());
    EXPECT_NE(report.verdict.find("не применим"), std::string::npos);
}
