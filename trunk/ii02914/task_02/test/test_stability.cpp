// Тесты модуля анализа устойчивости (Z-плоскость, граница |z| = 1).
#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <complex>
#include <sstream>
#include <string>
#include <vector>

#include "Model1_9.h"
#include "Model2_3.h"
#include "Model3_7.h"
#include "StabilityAnalyzer.h"

namespace {

    bool hasRootNear(const std::vector<std::complex<double>>& roots, std::complex<double> expected, double tol = 1e-7) {
        for (const auto& r : roots) {
            if (std::abs(r - expected) < tol) {
                return true;
            }
        }
        return false;
    }

    // max |y| на N шагах при единичном ступенчатом входе
    template <class M>
    double maxAbsOutput(M& model, int steps) {
        double peak = 0.0;
        for (int k = 0; k < steps; ++k) {
            peak = std::max(peak, std::abs(model.step(1.0)));
        }
        return peak;
    }

} // namespace

// =====================================================================
// Model 1.9: z^3 - a1*z^2 - a2*z - a3 = 0   (таблица: коэффициенты -> вердикт)
// =====================================================================
struct Cubic {
    std::string label;
    double a1, a2, a3;
    bool expected_stable;
};

class Model19Stability : public ::testing::TestWithParam<Cubic> {};

TEST_P(Model19Stability, VerdictMatchesRootsOnZPlane) {
    const Cubic& c = GetParam();
    const StabilityReport rep = StabilityAnalyzer::analyzeModel1_9(c.a1, c.a2, c.a3);

    EXPECT_EQ(rep.stable, c.expected_stable) << c.label;
    // Вердикт критерия Джури согласован с максимальным модулем корня
    if (c.expected_stable) {
        EXPECT_LT(rep.spectral_radius, 1.0) << c.label;
    } else {
        EXPECT_GT(rep.spectral_radius, 1.0 - 1e-6) << c.label;
    }
}

INSTANTIATE_TEST_SUITE_P(
    Coefficients, Model19Stability,
    ::testing::Values(
        // --- устойчивые (все |z| < 1)
        Cubic{"default_from_main", 0.4, 0.3, 0.1, true},   // max|z| ~ 0.874
        Cubic{"all_zero", 0.0, 0.0, 0.0, true},            // z^3 = 0
        Cubic{"single_pole_05", 0.5, 0.0, 0.0, true},
        Cubic{"mixed_signs", -0.5, 0.2, 0.1, true},        // max|z| = 0.5
        Cubic{"small_equal", 0.1, 0.1, 0.1, true},
        Cubic{"near_boundary_pos", 0.9, 0.0, 0.0, true},
        Cubic{"near_boundary_neg", -0.9, 0.0, 0.0, true},
        Cubic{"complex_pair_inside", 0.0, 0.0, 0.9, true}, // z^3 = 0.9, |z| = 0.9655
        // --- граница |z| = 1 (не асимптотически устойчивы -> false)
        Cubic{"root_z_eq_plus1", 0.5, 0.3, 0.2, false},    // P(1) = 0
        Cubic{"root_z_eq_minus1", -0.5, 0.7, 0.2, false},  // P(-1) = 0
        Cubic{"complex_pair_on_circle", 0.0, -1.0, 0.0, false}, // z = 0, +-i
        Cubic{"z_cubed_eq_plus1", 0.0, 0.0, 1.0, false},   // |a3| = 1
        Cubic{"z_cubed_eq_minus1", 0.0, 0.0, -1.0, false},
        Cubic{"a1_eq_1", 1.0, 0.0, 0.0, false},
        Cubic{"a1_eq_minus1", -1.0, 0.0, 0.0, false},
        // --- неустойчивые (есть |z| > 1)
        Cubic{"a1_gt_1", 1.5, 0.0, 0.0, false},
        Cubic{"a1_lt_minus1", -2.0, 0.0, 0.0, false},
        Cubic{"sum_gt_1", 0.5, 0.5, 0.5, false},
        Cubic{"a3_gt_1", 0.0, 0.0, 1.5, false},
        Cubic{"negative_a3", 0.3, 0.3, -1.2, false}),
    [](const ::testing::TestParamInfo<Cubic>& info) { return info.param.label; });

TEST(Model19StabilityTest, JuryCubicDirectCalls) {
    // P(z) = z^3 + c2*z^2 + c1*z + c0
    EXPECT_TRUE(StabilityAnalyzer::juryCubic(-0.4, -0.3, -0.1));
    EXPECT_FALSE(StabilityAnalyzer::juryCubic(-1.5, 0.0, 0.0));
    EXPECT_FALSE(StabilityAnalyzer::juryCubic(0.0, 0.0, -1.0)); // P(1) = 0      (z = 1 - корень)
    EXPECT_FALSE(StabilityAnalyzer::juryCubic(0.0, 0.0, 1.0));  // P(-1) = 0     (z = -1 - корень)
    EXPECT_FALSE(StabilityAnalyzer::juryCubic(0.0, 0.0, 2.0));  // |c0| > 1      (произведение корней)
    // z^3 + z = z (z^2 + 1): условия 1-3 выполнены, нарушено только условие 4 (корни +-i на окружности)
    EXPECT_FALSE(StabilityAnalyzer::juryCubic(0.0, 1.0, 0.0));
}

// =====================================================================
// Корни характеристического уравнения
// =====================================================================
TEST(RootsTest, RealRootsOfFactoredPolynomial) {
    // z^3 - 0.5*z^2 = z^2 (z - 0.5): корни {0.5, 0, 0}
    const auto roots = StabilityAnalyzer::rootsModel1_9(0.5, 0.0, 0.0);
    ASSERT_EQ(roots.size(), 3u);
    EXPECT_TRUE(hasRootNear(roots, {0.5, 0.0}));
    EXPECT_TRUE(hasRootNear(roots, {0.0, 0.0}, 1e-4)); // кратный корень: точность ниже
}

TEST(RootsTest, ComplexPairOnUnitCircle) {
    // z^3 + z = z (z^2 + 1): корни {0, +i, -i}
    const auto roots = StabilityAnalyzer::rootsModel1_9(0.0, -1.0, 0.0);
    EXPECT_TRUE(hasRootNear(roots, {0.0, 1.0}));
    EXPECT_TRUE(hasRootNear(roots, {0.0, -1.0}));
    EXPECT_TRUE(hasRootNear(roots, {0.0, 0.0}));
    EXPECT_NEAR(StabilityAnalyzer::spectralRadius(roots), 1.0, 1e-9);
}

TEST(RootsTest, CubeRootsOfEighth) {
    // z^3 = 0.125  =>  |z| = 0.5 для всех трёх корней
    const auto roots = StabilityAnalyzer::rootsModel1_9(0.0, 0.0, 0.125);
    for (const auto& r : roots) {
        EXPECT_NEAR(std::abs(r), 0.5, 1e-9);
    }
    EXPECT_TRUE(hasRootNear(roots, {0.5, 0.0}));
}

TEST(RootsTest, EveryReturnedRootSatisfiesTheEquation) {
    const double sets[][3] = {{0.4, 0.3, 0.1}, {-0.5, 0.2, 0.1}, {1.5, -0.7, 0.3}, {0.0, 0.0, -1.2}};
    for (const auto& s : sets) {
        for (const auto& z : StabilityAnalyzer::rootsModel1_9(s[0], s[1], s[2])) {
            const std::complex<double> residual = z * z * z - s[0] * z * z - s[1] * z - s[2];
            EXPECT_LT(std::abs(residual), 1e-9);
        }
    }
}

TEST(RootsTest, SpectralRadiusOfEmptySetIsZero) {
    EXPECT_DOUBLE_EQ(StabilityAnalyzer::spectralRadius({}), 0.0);
}

TEST(RootsTest, SpectralRadiusPicksLargestModulus) {
    const std::vector<std::complex<double>> roots = {{0.5, 0.0}, {0.0, -2.0}, {1.0, 1.0}};
    EXPECT_DOUBLE_EQ(StabilityAnalyzer::spectralRadius(roots), 2.0);
}

// =====================================================================
// Model 2.3: z - alpha = 0
// =====================================================================
TEST(Model23StabilityTest, StableForAbsAlphaLessThanOne) {
    for (double alpha : {0.0, 0.5, -0.8, 0.999, -0.999}) {
        EXPECT_TRUE(StabilityAnalyzer::analyzeModel2_3(alpha).stable) << "alpha = " << alpha;
    }
}

TEST(Model23StabilityTest, BoundaryAbsAlphaEqualsOneIsNotStable) {
    EXPECT_FALSE(StabilityAnalyzer::analyzeModel2_3(1.0).stable);
    EXPECT_FALSE(StabilityAnalyzer::analyzeModel2_3(-1.0).stable);
    EXPECT_DOUBLE_EQ(StabilityAnalyzer::analyzeModel2_3(-1.0).spectral_radius, 1.0);
}

TEST(Model23StabilityTest, UnstableForAbsAlphaGreaterThanOne) {
    EXPECT_FALSE(StabilityAnalyzer::analyzeModel2_3(1.5).stable);
    EXPECT_FALSE(StabilityAnalyzer::analyzeModel2_3(-2.0).stable);
    EXPECT_DOUBLE_EQ(StabilityAnalyzer::analyzeModel2_3(-2.0).spectral_radius, 2.0);
}

// =====================================================================
// Model 3.7 (Эйлер): z = 1 - dt*exp(a)
// =====================================================================
TEST(Model37StabilityTest, StableWhenStepIsSmallEnough) {
    // a=0.5, dt=0.1:  z = 1 - 0.1*exp(0.5) ~ 0.835
    const StabilityReport rep = StabilityAnalyzer::analyzeModel3_7(0.5, 0.1);
    EXPECT_TRUE(rep.stable);
    EXPECT_NEAR(rep.spectral_radius, 1.0 - 0.1 * std::exp(0.5), 1e-12);
    EXPECT_TRUE(StabilityAnalyzer::analyzeModel3_7(0.0, 1.0).stable); // z = 0 (мёртвая сетка)
}

TEST(Model37StabilityTest, BoundaryDtTimesExpEqualsTwo) {
    // a=0, dt=2:  z = -1  =>  граница
    EXPECT_FALSE(StabilityAnalyzer::analyzeModel3_7(0.0, 2.0).stable);
    // dt = 0: z = 1  =>  граница (нет развития во времени)
    EXPECT_FALSE(StabilityAnalyzer::analyzeModel3_7(0.0, 0.0).stable);
}

TEST(Model37StabilityTest, UnstableWhenStepTooLargeOrNegative) {
    EXPECT_FALSE(StabilityAnalyzer::analyzeModel3_7(0.0, 3.0).stable);  // z = -2
    EXPECT_FALSE(StabilityAnalyzer::analyzeModel3_7(0.0, -0.5).stable); // z = 1.5
}

// =====================================================================
// Согласованность анализа с поведением реальных моделей
// =====================================================================
TEST(StabilityVsSimulationTest, StableModel19StaysBounded) {
    Model1_9 m(0.4, 0.3, 0.1, 0.5, 0.0);
    ASSERT_TRUE(StabilityAnalyzer::analyzeModel1_9(0.4, 0.3, 0.1).stable);
    EXPECT_LT(maxAbsOutput(m, 200), 10.0);
}

TEST(StabilityVsSimulationTest, UnstableModel19Diverges) {
    Model1_9 m(1.5, 0.0, 0.0, 1.0, 0.0);
    ASSERT_FALSE(StabilityAnalyzer::analyzeModel1_9(1.5, 0.0, 0.0).stable);
    EXPECT_GT(maxAbsOutput(m, 100), 1e12); // 1.5^100 ~ 4e17
}

TEST(StabilityVsSimulationTest, UnstableModel23Diverges) {
    Model2_3 m(1.5, 1.0, 0.0, 0.0);
    ASSERT_FALSE(StabilityAnalyzer::analyzeModel2_3(1.5).stable);
    EXPECT_GT(maxAbsOutput(m, 100), 1e12);
}

TEST(StabilityVsSimulationTest, EulerWithTooLargeStepDiverges) {
    // a=0, dt=3  =>  z = -2: колебания с нарастающей амплитудой
    Model3_7 m(0.0, 1.0, 3.0, 0.0);
    ASSERT_FALSE(StabilityAnalyzer::analyzeModel3_7(0.0, 3.0).stable);
    EXPECT_GT(maxAbsOutput(m, 60), 1e12);
}

// =====================================================================
// Предупреждение в консоль перед началом симуляции
// =====================================================================
TEST(WarningTest, NoOutputForStableSystem) {
    std::ostringstream os;
    const bool warned = StabilityAnalyzer::warnIfUnstable(os, "Model 1.9", StabilityAnalyzer::analyzeModel1_9(0.4, 0.3, 0.1));
    EXPECT_FALSE(warned);
    EXPECT_TRUE(os.str().empty());
}

TEST(WarningTest, WarnsForDivergingSystem) {
    std::ostringstream os;
    const bool warned = StabilityAnalyzer::warnIfUnstable(os, "Model 1.9", StabilityAnalyzer::analyzeModel1_9(1.5, 0.0, 0.0));
    EXPECT_TRUE(warned);
    EXPECT_NE(os.str().find("WARNING"), std::string::npos);
    EXPECT_NE(os.str().find("Model 1.9"), std::string::npos);
    EXPECT_NE(os.str().find("1.5"), std::string::npos); // выводится max|z|
}

TEST(WarningTest, WarnsOnTheBoundary) {
    std::ostringstream os;
    EXPECT_TRUE(StabilityAnalyzer::warnIfUnstable(os, "Model 2.3", StabilityAnalyzer::analyzeModel2_3(1.0)));
    EXPECT_FALSE(os.str().empty());
}
