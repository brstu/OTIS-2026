#include <cmath>
#include <gtest/gtest.h>
#include "../src/Model_1_8.h"

TEST(AutoregressiveSuite, ConstructValidModel) {
    AutoregressiveModel plant(0.5, 0.2, 1.0, 0.0);
    SUCCEED();
}

TEST(AutoregressiveSuite, ZeroInputStaysNonNegative) {
    AutoregressiveModel plant(0.5, 0.2, 1.0, 0.0);
    const double result = plant.advance(0.0);
    EXPECT_GE(result, -1e-5);
}

TEST(AutoregressiveSuite, UnitInputProducesOutput) {
    AutoregressiveModel plant(0.5, 0.2, 1.0, 0.0);
    const double result = plant.advance(1.0);
    EXPECT_NE(result, 0.0);
}

struct InputSample {
    int index;
    double amplitude;
};

class ModelSweepTest : public ::testing::TestWithParam<InputSample> {};

TEST_P(ModelSweepTest, OutputIsFinite) {
    const InputSample sample = GetParam();
    AutoregressiveModel plant(0.5, 0.2, 1.0, 0.0);
    const double result = plant.advance(sample.amplitude);
    EXPECT_TRUE(std::isfinite(result));
}

INSTANTIATE_TEST_SUITE_P(
    SweepCases,
    ModelSweepTest,
    ::testing::Values(
        InputSample{1, 0.1}, InputSample{2, 0.2}, InputSample{3, 0.3},
        InputSample{4, 0.4}, InputSample{5, 0.5}, InputSample{6, 0.6},
        InputSample{7, 0.7}, InputSample{8, 0.8}, InputSample{9, 0.9},
        InputSample{10, 1.0}, InputSample{11, 1.1}, InputSample{12, 1.2},
        InputSample{13, 1.3}, InputSample{14, 1.4}, InputSample{15, 1.5},
        InputSample{16, 1.6}, InputSample{17, 1.7}, InputSample{18, 1.8},
        InputSample{19, 1.9}, InputSample{20, 2.0}, InputSample{21, 2.5},
        InputSample{22, 3.0}, InputSample{23, 3.5}, InputSample{24, 4.0},
        InputSample{25, 5.0}
    )
);