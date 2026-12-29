#include <gtest/gtest.h>
#include <sstream>
#include "StabilityAnalyzer.h"

// ---------- устойчивые значения: |a| < 1 -> true ----------

class StableA : public ::testing::TestWithParam<double>
{
};

TEST_P(StableA, IsStable)
{
    EXPECT_TRUE(isStable(pole11(GetParam())));
    EXPECT_TRUE(isStable(pole25(GetParam())));
}

INSTANTIATE_TEST_SUITE_P(Values, StableA, ::testing::Values(0.0, 0.5, -0.5, 0.99));

// ---------- расходящиеся значения: |a| > 1 -> false ----------

class UnstableA : public ::testing::TestWithParam<double>
{
};

TEST_P(UnstableA, IsNotStable)
{
    EXPECT_FALSE(isStable(pole11(GetParam())));
    EXPECT_FALSE(isStable(pole25(GetParam())));
}

INSTANTIATE_TEST_SUITE_P(Values, UnstableA, ::testing::Values(1.01, 1.5, -2.0, 10.0));

// ---------- граница |z| = 1 ----------

TEST(Stability, BoundaryIsNotStable)
{
    EXPECT_FALSE(isStable(1.0));
    EXPECT_FALSE(isStable(-1.0));
}

TEST(Stability, IntegratorModel39PoleIsOne)
{
    EXPECT_EQ(1.0, pole39());
    EXPECT_FALSE(isStable(pole39()));
}

// ---------- предупреждение в консоль ----------

TEST(Warning, UnstablePrintsWarning)
{
    std::ostringstream out;
    EXPECT_TRUE(warnIfUnstable("1.1", pole11(1.5), out));
    EXPECT_NE(std::string::npos, out.str().find("WARNING"));
    EXPECT_NE(std::string::npos, out.str().find("1.1"));
}

TEST(Warning, StablePrintsNothing)
{
    std::ostringstream out;
    EXPECT_FALSE(warnIfUnstable("1.1", pole11(0.5), out));
    EXPECT_TRUE(out.str().empty());
}

TEST(Warning, Model39AlwaysWarns)
{
    std::ostringstream out;
    EXPECT_TRUE(warnIfUnstable("3.9", pole39(), out));
}