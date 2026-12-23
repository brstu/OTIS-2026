/**
 * @file test_plants.cpp
 * @brief unit tests for variant 16 plant models (1.6, 2.10, 3.4).
 */

#include <gtest/gtest.h>
#include <cmath>
#include "plant_models.hpp"

using namespace std;

TEST(PlantsSuite, ThirdOrderLinear1_6) {
    LinearPlant1_6 plant(0.5, 0.2, 0.1, 0.4, 1.0);
    EXPECT_EQ(plant.title(), "Model 1.6");
    EXPECT_DOUBLE_EQ(plant.currentOutput(), 1.0);

    // step 1: 0.5*1.0 + 0.2*0 + 0.1*0 + 0.4*2.0 = 1.3
    double y1 = plant.advance(2.0);
    EXPECT_NEAR(y1, 1.3, 1e-9);

    // step 2: 0.5*1.3 + 0.2*1.0 + 0.1*0 + 0.4*0 = 0.85
    double y2 = plant.advance(0.0);
    EXPECT_NEAR(y2, 0.85, 1e-9);

    // step 3: 0.5*0.85 + 0.2*1.3 + 0.1*1.0 + 0 = 0.785
    double y3 = plant.advance(0.0);
    EXPECT_NEAR(y3, 0.785, 1e-9);

    plant.reinitialize(3.0);
    EXPECT_DOUBLE_EQ(plant.currentOutput(), 3.0);
}

TEST(PlantsSuite, NonlinearTanh2_10) {
    NonlinearPlant2_10 plant(0.7, 0.6, 0.0);
    EXPECT_EQ(plant.title(), "Model 2.10");

    EXPECT_NEAR(plant.advance(0.0), 0.0, 1e-9);
    EXPECT_NEAR(plant.advance(1.0), 0.6 * tanh(1.0), 1e-9);

    plant.reinitialize(0.0);
    EXPECT_NEAR(plant.advance(-1.0), -0.6 * tanh(1.0), 1e-9);
}

TEST(PlantsSuite, QuadraticDecay3_4) {
    DecayPlant3_4 plant(0.05, 0.1, 2.0);
    EXPECT_EQ(plant.title(), "Model 3.4");

    // 2.0 + 0.1 * (-0.05 * 4.0) + 0.5 = 2.0 - 0.02 + 0.5 = 2.48
    double y1 = plant.advance(0.5);
    EXPECT_NEAR(y1, 2.48, 1e-9);
}

TEST(PlantsSuite, BuilderSwitchesKinds) {
    PlantParams p = {0.5, 0.2, 0.1, 0.4, 0.1, 0.0};
    PlantBase* a = buildPlant(PlantKind::LINEAR_1_6, p);
    PlantBase* b = buildPlant(PlantKind::NONLINEAR_2_10, p);
    PlantBase* c = buildPlant(PlantKind::DECAY_3_4, p);

    EXPECT_EQ(a->title(), "Model 1.6");
    EXPECT_EQ(b->title(), "Model 2.10");
    EXPECT_EQ(c->title(), "Model 3.4");

    delete a;
    delete b;
    delete c;
}
