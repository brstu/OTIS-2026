#include <gtest/gtest.h>
#include "../src/StabilityAnalyzer.h"

TEST(StabilitySuite, AcceptsStablePair) {
    EXPECT_TRUE(StabilityCheck::isSecondOrderStable(0.5, 0.2));
}

TEST(StabilitySuite, RejectsUnstablePair) {
    EXPECT_FALSE(StabilityCheck::isSecondOrderStable(1.5, 0.2));
}