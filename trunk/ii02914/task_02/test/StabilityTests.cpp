#include "Stability.h"
#include <gtest/gtest.h>
#include <cmath>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>

namespace otis14 {
namespace {
struct Coefficients {
    double a1, a2;
    Status expected;
};
class StabilityTest : public testing::TestWithParam<Coefficients> {};
TEST_P(StabilityTest, RootsAndWarning) {
    const auto p = GetParam();
    const auto result = analyze(p.a1, p.a2);
    EXPECT_EQ(result.status, p.expected);
    EXPECT_EQ(result.isStable(), p.expected == Status::stable);
    EXPECT_NEAR(std::abs(result.z1 + result.z2 - p.a1), 0, 1e-12);
    EXPECT_NEAR(std::abs(result.z1 * result.z2 + p.a2), 0, 1e-12);
    std::ostringstream message;
    printStability(message, result);
    EXPECT_EQ(message.str().find("WARNING") != std::string::npos, p.expected != Status::stable);
}
INSTANTIATE_TEST_SUITE_P(ZPlane, StabilityTest, testing::Values(
    Coefficients{0,0,Status::stable}, Coefficients{0.6,-0.15,Status::stable},
    Coefficients{1,-0.25,Status::stable}, Coefficients{-0.3,0.2,Status::stable},
    Coefficients{0.999999,0,Status::stable}, Coefficients{0,-0.999999,Status::stable},
    Coefficients{1,0,Status::marginal}, Coefficients{-1,0,Status::marginal},
    Coefficients{0.8,0.2,Status::marginal}, Coefficients{0,1,Status::marginal},
    Coefficients{0,-1,Status::marginal}, Coefficients{1,-1,Status::marginal},
    Coefficients{2,-1,Status::unstable}, Coefficients{-2,-1,Status::unstable},
    Coefficients{1.000001,0,Status::unstable}, Coefficients{-1.1,0,Status::unstable},
    Coefficients{0,-1.000001,Status::unstable}, Coefficients{1.5,0.1,Status::unstable}));

TEST(Stability, TaskOneComplexPair) {
    const auto roots = analyze(0.6, -0.15);
    EXPECT_NEAR(roots.z1.real(), 0.3, 1e-12);
    EXPECT_NEAR(roots.z1.imag(), std::sqrt(0.06), 1e-12);
    EXPECT_NEAR(std::abs(roots.z2), std::sqrt(0.15), 1e-12);
}
TEST(Stability, NonFiniteInput) {
    EXPECT_THROW(analyze(std::numeric_limits<double>::infinity(), 0), std::invalid_argument);
    EXPECT_THROW(analyze(0, std::numeric_limits<double>::quiet_NaN()), std::invalid_argument);
}
}
}
