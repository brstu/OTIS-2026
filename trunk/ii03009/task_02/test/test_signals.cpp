#include <gtest/gtest.h>
#include "../src/InputSignal.h"

TEST(SignalGeneratorSuite, StepBehavior) {
    EXPECT_EQ(SignalSource::step(-1), 0.0);
    EXPECT_EQ(SignalSource::step(0), 1.0);
}

TEST(SignalGeneratorSuite, ImpulseAtOrigin) {
    EXPECT_EQ(SignalSource::impulse(0), 1.0);
}