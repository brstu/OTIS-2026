#include "stability.hpp"

#include <gtest/gtest.h>

#include <limits>
#include <stdexcept>

struct StabilityCase {
    double coefficient;
    bool stable;
};

class StabilityTest : public testing::TestWithParam<StabilityCase> {};

TEST_P(StabilityTest, ClassifiesCharacteristicRoot) {
    const auto [coefficient, stable] = GetParam();
    const auto result = analyzeLinearStability(coefficient);
    EXPECT_DOUBLE_EQ(result.root, coefficient);
    EXPECT_EQ(result.asymptoticallyStable, stable);
}

INSTANTIATE_TEST_SUITE_P(RealRoots, StabilityTest, testing::Values(
    StabilityCase{0.0, true}, StabilityCase{0.7, true}, StabilityCase{-0.7, true},
    StabilityCase{1.0, false}, StabilityCase{-1.0, false},
    StabilityCase{1.2, false}, StabilityCase{-1.2, false}
));

TEST(Stability, RejectsNonFiniteCoefficients) {
    EXPECT_THROW(analyzeLinearStability(std::numeric_limits<double>::infinity()),
                 std::invalid_argument);
    EXPECT_THROW(analyzeLinearStability(std::numeric_limits<double>::quiet_NaN()),
                 std::invalid_argument);
}

