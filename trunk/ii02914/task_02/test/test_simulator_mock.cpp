// Тестирование режимов управления с подменой входного сигнала (Google Mock).
#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <cmath>
#include <string>

#include "Model1_9.h"
#include "Model2_3.h"
#include "Model3_7.h"
#include "SignalSource.h"
#include "Simulator.h"

using ::testing::_;
using ::testing::InSequence;
using ::testing::Invoke;
using ::testing::Return;
using ::testing::StrictMock;

namespace {

    class MockSignalSource : public SignalSource {
    public:
        MOCK_METHOD(double, value, (int step_k), (override));
        MOCK_METHOD(std::string, name, (), (const, override));
    };

    constexpr double kTol = 1e-12;

} // namespace

// ------------------------------------------------- контракт Simulator <-> источник
TEST(SimulatorMockTest, AsksSourceExactlyOncePerStepInOrder) {
    StrictMock<MockSignalSource> src; // любой незапланированный вызов (напр. name()) - ошибка
    Model2_3 model(0.6, 0.4, 0.2, 0.0);
    {
        InSequence seq;
        EXPECT_CALL(src, value(0)).WillOnce(Return(1.0));
        EXPECT_CALL(src, value(1)).WillOnce(Return(1.0));
        EXPECT_CALL(src, value(2)).WillOnce(Return(1.0));
        EXPECT_CALL(src, value(3)).WillOnce(Return(1.0));
    }
    const SimulationResult r = Simulator::run(model, src, 4);
    EXPECT_EQ(r.u.size(), 4u);
    EXPECT_EQ(r.y.size(), 4u);
}

TEST(SimulatorMockTest, ZeroOrNegativeStepsNeverTouchesTheSource) {
    StrictMock<MockSignalSource> src;
    Model2_3 model(0.6, 0.4, 0.2, 0.0);
    EXPECT_CALL(src, value(_)).Times(0);

    EXPECT_TRUE(Simulator::run(model, src, 0).y.empty());
    EXPECT_TRUE(Simulator::run(model, src, -5).u.empty());
}

// ------------------------------------------------------------ режимы управления
TEST(SimulatorMockTest, StepMode_Model19_MatchesHandCalculation) {
    MockSignalSource src;
    EXPECT_CALL(src, value(_)).WillRepeatedly(Return(1.0)); // ступенька u = 1
    Model1_9 model(0.4, 0.3, 0.1, 0.5, 0.0);

    const SimulationResult r = Simulator::run(model, src, 4);
    ASSERT_EQ(r.y.size(), 4u);
    EXPECT_NEAR(r.y[0], 0.5, kTol);
    EXPECT_NEAR(r.y[1], 0.7, kTol);
    EXPECT_NEAR(r.y[2], 0.93, kTol);
    EXPECT_NEAR(r.y[3], 1.132, kTol);
    for (double u : r.u) {
        EXPECT_DOUBLE_EQ(u, 1.0);
    }
}

TEST(SimulatorMockTest, ImpulseMode_Model23_DecaysAfterSingleKick) {
    MockSignalSource src;
    {
        InSequence seq;
        EXPECT_CALL(src, value(0)).WillOnce(Return(1.0));          // импульс
        EXPECT_CALL(src, value(_)).WillRepeatedly(Return(0.0));    // дальше тишина
    }
    Model2_3 model(0.6, 0.4, 0.2, 0.0);

    const SimulationResult r = Simulator::run(model, src, 4);
    EXPECT_NEAR(r.y[0], 0.32, kTol);
    EXPECT_NEAR(r.y[1], 0.192, kTol);
    EXPECT_NEAR(r.y[2], 0.1152, kTol);
    EXPECT_NEAR(r.y[3], 0.06912, kTol);
}

TEST(SimulatorMockTest, HarmonicMode_Model37_MatchesIndependentEulerRecurrence) {
    MockSignalSource src;
    EXPECT_CALL(src, value(_)).WillRepeatedly(Invoke([](int k) { return std::sin(0.4 * k); }));
    constexpr double a = 0.5, b = 0.8, dt = 0.1;
    Model3_7 model(a, b, dt, 0.0);

    const SimulationResult r = Simulator::run(model, src, 25);

    // Независимая рекуррента, записанная в тесте напрямую
    double y = 0.0;
    for (int k = 0; k < 25; ++k) {
        y = y + dt * (-std::exp(a) * y + b * std::sin(0.4 * k));
        EXPECT_NEAR(r.y[static_cast<std::size_t>(k)], y, 1e-12) << "k = " << k;
    }
}

TEST(SimulatorMockTest, ScriptedArbitrarySequenceIsReproducedInResult) {
    MockSignalSource src;
    {
        InSequence seq;
        EXPECT_CALL(src, value(0)).WillOnce(Return(2.0));
        EXPECT_CALL(src, value(1)).WillOnce(Return(-1.0));
        EXPECT_CALL(src, value(2)).WillOnce(Return(0.5));
    }
    Model1_9 model(0.0, 0.0, 0.0, 1.0, 0.0); // y = u (без памяти)

    const SimulationResult r = Simulator::run(model, src, 3);
    EXPECT_THAT(r.u, ::testing::ElementsAre(2.0, -1.0, 0.5));
    EXPECT_THAT(r.y, ::testing::ElementsAre(2.0, -1.0, 0.5));
}

TEST(SimulatorMockTest, ZeroSignalKeepsModelAtRest) {
    MockSignalSource src;
    EXPECT_CALL(src, value(_)).WillRepeatedly(Return(0.0));
    Model1_9 model(0.4, 0.3, 0.1, 0.5, 0.0);

    const SimulationResult r = Simulator::run(model, src, 20);
    for (double y : r.y) {
        EXPECT_DOUBLE_EQ(y, 0.0);
    }
}

// --------------------------------------- те же режимы, но с реальным источником
TEST(SimulatorRealSourceTest, ImpulseThroughBuiltinSourceMatchesMockedResult) {
    BuiltinSignalSource impulse(SignalType::IMPULSE);
    Model2_3 model(0.6, 0.4, 0.2, 0.0);

    const SimulationResult r = Simulator::run(model, impulse, 3);
    EXPECT_NEAR(r.y[0], 0.32, kTol);
    EXPECT_NEAR(r.y[1], 0.192, kTol);
    EXPECT_NEAR(r.y[2], 0.1152, kTol);
}

TEST(SimulatorRealSourceTest, ResultsAreReproducibleAfterReset) {
    BuiltinSignalSource step(SignalType::STEP);
    Model1_9 model(0.4, 0.3, 0.1, 0.5, 0.0);

    const SimulationResult first = Simulator::run(model, step, 10);
    model.reset(0.0);
    const SimulationResult second = Simulator::run(model, step, 10);
    EXPECT_EQ(first.y, second.y);
}
