/**
 * @file test_loop.cpp
 * @brief Тесты замкнутого контура: режимы А и Б, Google Mock, TEST_P, метрики, CSV.
 */
#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <limits>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "ControlLoop.h"
#include "CsvExport.h"
#include "Metrics.h"
#include "PidController.h"
#include "Plant.h"

using ::testing::DoubleEq;
using ::testing::InSequence;
using ::testing::Return;
using ::testing::_;

namespace {

constexpr double kDt = 0.1;

LoopConfig fixedSteps(std::size_t n) {
    LoopConfig c;
    c.mode = SimulationMode::FixedSteps;
    c.steps = n;
    c.dt = kDt;
    return c;
}

LoopConfig untilSteady(double epsilon, std::size_t maxSteps) {
    LoopConfig c;
    c.mode = SimulationMode::UntilSteadyState;
    c.epsilon = epsilon;
    c.maxSteps = maxSteps;
    c.dt = kDt;
    return c;
}

/// Результат с заданными выходами (время k*dt, уставка w) для проверки метрик.
LoopResult makeResult(double w, const std::vector<double>& outputs) {
    LoopResult r;
    for (std::size_t k = 0; k < outputs.size(); ++k) {
        r.time.push_back(static_cast<double>(k) * kDt);
        r.setpoint.push_back(w);
        r.output.push_back(outputs[k]);
        r.control.push_back(0.0);
        r.error.push_back(w - outputs[k]);
    }
    return r;
}

}  // namespace

// ============================================================================
// Подменные объекты (Google Mock)
// ============================================================================

class MockPlant : public IPlant {
public:
    MOCK_METHOD(double, output, (), (const, override));
    MOCK_METHOD(double, step, (double u), (override));
    MOCK_METHOD(void, reset, (), (override));
    MOCK_METHOD(std::string, name, (), (const, override));
};

class MockController : public IController {
public:
    MOCK_METHOD(double, update, (double error), (override));
    MOCK_METHOD(void, reset, (), (override));
};

// ============================================================================
// Режим А: фиксированное число шагов (mock-объекты)
// ============================================================================

TEST(ModeAMockTest, CallsControllerAndPlantOncePerStepInOrder) {
    MockPlant plant;
    MockController controller;

    {
        InSequence sequence;
        EXPECT_CALL(plant, output()).WillOnce(Return(2.0));
        // k = 0: y = 2, e = 8
        EXPECT_CALL(controller, update(DoubleEq(8.0))).WillOnce(Return(5.0));
        EXPECT_CALL(plant, step(DoubleEq(5.0))).WillOnce(Return(4.0));
        // k = 1: y = 4, e = 6
        EXPECT_CALL(controller, update(DoubleEq(6.0))).WillOnce(Return(6.0));
        EXPECT_CALL(plant, step(DoubleEq(6.0))).WillOnce(Return(9.0));
        // k = 2: y = 9, e = 1
        EXPECT_CALL(controller, update(DoubleEq(1.0))).WillOnce(Return(1.0));
        EXPECT_CALL(plant, step(DoubleEq(1.0))).WillOnce(Return(9.5));
    }

    const LoopResult r = runControlLoop(plant, controller, 10.0, fixedSteps(3));

    ASSERT_EQ(r.size(), 3u);
    EXPECT_EQ(r.output, (std::vector<double>{2.0, 4.0, 9.0}));
    EXPECT_EQ(r.control, (std::vector<double>{5.0, 6.0, 1.0}));
    EXPECT_EQ(r.error, (std::vector<double>{8.0, 6.0, 1.0}));
    EXPECT_FALSE(r.settled);
    EXPECT_FALSE(r.diverged);
}

TEST(ModeAMockTest, TimeAxisAndSetpointAreRecorded) {
    MockPlant plant;
    MockController controller;
    EXPECT_CALL(plant, output()).WillOnce(Return(0.0));
    EXPECT_CALL(controller, update(_)).Times(4).WillRepeatedly(Return(1.0));
    EXPECT_CALL(plant, step(_)).Times(4).WillRepeatedly(Return(0.0));

    const LoopResult r = runControlLoop(plant, controller, 7.5, fixedSteps(4));

    ASSERT_EQ(r.size(), 4u);
    EXPECT_NEAR(r.time[0], 0.0, 1e-12);
    EXPECT_NEAR(r.time[3], 0.3, 1e-12);
    for (double w : r.setpoint) {
        EXPECT_DOUBLE_EQ(w, 7.5);
    }
}

TEST(ModeAMockTest, DivergedOutputStopsTheLoop) {
    MockPlant plant;
    MockController controller;
    EXPECT_CALL(plant, output()).WillOnce(Return(1.0));
    EXPECT_CALL(controller, update(_)).Times(1).WillRepeatedly(Return(1.0));
    EXPECT_CALL(plant, step(_)).WillOnce(Return(std::numeric_limits<double>::infinity()));

    const LoopResult r = runControlLoop(plant, controller, 10.0, fixedSteps(5));

    EXPECT_TRUE(r.diverged);
    EXPECT_EQ(r.size(), 1u);
}

// ============================================================================
// Режим Б: до достижения |e| <= epsilon (mock-объекты)
// ============================================================================

TEST(ModeBMockTest, StopsAtFirstStepWithinEpsilon) {
    MockPlant plant;
    MockController controller;

    {
        InSequence sequence;
        EXPECT_CALL(plant, output()).WillOnce(Return(2.0));
        EXPECT_CALL(controller, update(DoubleEq(8.0))).WillOnce(Return(7.0));
        EXPECT_CALL(plant, step(DoubleEq(7.0))).WillOnce(Return(9.8));
    }

    const LoopResult r = runControlLoop(plant, controller, 10.0, untilSteady(0.5, 100));

    ASSERT_EQ(r.size(), 2u);
    EXPECT_TRUE(r.settled);
    EXPECT_NEAR(r.error.back(), 0.2, 1e-12);
    EXPECT_DOUBLE_EQ(r.control.back(), 7.0);   // на последнем шаге управление не вычисляется
}

TEST(ModeBMockTest, AlreadyInsideToleranceMakesNoControlCalls) {
    MockPlant plant;
    MockController controller;
    EXPECT_CALL(plant, output()).WillOnce(Return(9.95));
    EXPECT_CALL(controller, update(_)).Times(0);
    EXPECT_CALL(plant, step(_)).Times(0);

    const LoopResult r = runControlLoop(plant, controller, 10.0, untilSteady(0.1, 100));

    EXPECT_EQ(r.size(), 1u);
    EXPECT_TRUE(r.settled);
}

TEST(ModeBMockTest, StepLimitPreventsEndlessLoop) {
    MockPlant plant;
    MockController controller;
    EXPECT_CALL(plant, output()).WillOnce(Return(0.0));
    EXPECT_CALL(controller, update(_)).Times(3).WillRepeatedly(Return(1.0));
    EXPECT_CALL(plant, step(_)).Times(3).WillRepeatedly(Return(0.0));

    const LoopResult r = runControlLoop(plant, controller, 10.0, untilSteady(0.1, 3));

    EXPECT_EQ(r.size(), 3u);
    EXPECT_FALSE(r.settled);
}

TEST(ModeBMockTest, ToleranceBoundaryIsInclusive) {
    MockPlant plant;
    MockController controller;
    // |e| = 0.5 при epsilon = 0.5 уже считается достижением режима
    EXPECT_CALL(plant, output()).WillOnce(Return(9.5));
    EXPECT_CALL(controller, update(_)).Times(0);
    EXPECT_CALL(plant, step(_)).Times(0);

    const LoopResult r = runControlLoop(plant, controller, 10.0, untilSteady(0.5, 10));

    EXPECT_TRUE(r.settled);
}

// ============================================================================
// Проверка настроек
// ============================================================================

TEST(LoopValidationTest, RejectsInvalidConfigurations) {
    const auto plant = makeLinearPlant(0.9, 0.02, 0.08, kDt);
    PidController pid(PidParams{});

    EXPECT_THROW(runControlLoop(*plant, pid, 10.0, fixedSteps(0)), std::invalid_argument);
    EXPECT_THROW(runControlLoop(*plant, pid, 10.0, untilSteady(0.0, 10)), std::invalid_argument);
    EXPECT_THROW(runControlLoop(*plant, pid, 10.0, untilSteady(-1.0, 10)), std::invalid_argument);
    EXPECT_THROW(runControlLoop(*plant, pid, 10.0, untilSteady(0.1, 0)), std::invalid_argument);

    LoopConfig badStep = fixedSteps(5);
    badStep.dt = 0.0;
    EXPECT_THROW(runControlLoop(*plant, pid, 10.0, badStep), std::invalid_argument);

    EXPECT_THROW(runControlLoop(*plant, pid, std::numeric_limits<double>::quiet_NaN(), fixedSteps(5)),
                 std::invalid_argument);
}

// ============================================================================
// Реальный регулятор и реальный объект: параметризованные тесты (TEST_P)
// ============================================================================

struct SetpointCase {
    double setpoint;   ///< заданная температура
};

class LinearPlantPidTest : public ::testing::TestWithParam<SetpointCase> {
protected:
    static PidParams pidParams() {
        PidParams p;
        p.kp = 2.5;
        p.ki = 2.5;
        p.kd = 0.2;
        p.dt = kDt;
        p.uMin = 0.0;
        p.uMax = 100.0;
        return p;
    }
};

TEST_P(LinearPlantPidTest, ModeAReachesSetpointWithoutSteadyStateError) {
    const double w = GetParam().setpoint;
    const auto plant = makeLinearPlant(0.9, 0.02, 0.08, kDt);
    PidController pid(pidParams());

    const LoopResult r = runControlLoop(*plant, pid, w, fixedSteps(400));

    ASSERT_EQ(r.size(), 400u);
    EXPECT_NEAR(r.output.back(), w, 1e-3) << "setpoint = " << w;
}

TEST_P(LinearPlantPidTest, ModeBSettlesWithinEpsilon) {
    const double w = GetParam().setpoint;
    const auto plant = makeLinearPlant(0.9, 0.02, 0.08, kDt);
    PidController pid(pidParams());

    const LoopResult r = runControlLoop(*plant, pid, w, untilSteady(0.05, 5000));

    EXPECT_TRUE(r.settled) << "setpoint = " << w;
    EXPECT_LE(std::fabs(r.error.back()), 0.05);
    EXPECT_LT(r.size(), 5000u);
}

TEST_P(LinearPlantPidTest, ControlStaysInsideActuatorLimits) {
    const double w = GetParam().setpoint;
    const auto plant = makeLinearPlant(0.9, 0.02, 0.08, kDt);
    PidController pid(pidParams());

    const LoopResult r = runControlLoop(*plant, pid, w, fixedSteps(200));

    for (double u : r.control) {
        EXPECT_GE(u, 0.0);
        EXPECT_LE(u, 100.0);
    }
}

INSTANTIATE_TEST_SUITE_P(
    Setpoints,
    LinearPlantPidTest,
    ::testing::Values(SetpointCase{20.0}, SetpointCase{50.0}, SetpointCase{80.0})
);

// Все три объекта варианта: переключение объекта управления

struct PlantCase {
    int plantId;        ///< 1 - модель 1.10, 2 - модель 2.2, 3 - модель 3.4
    double kp;
    double ki;
    double kd;
};

class PlantSwitchingTest : public ::testing::TestWithParam<PlantCase> {};

TEST_P(PlantSwitchingTest, EveryPlantReachesSetpoint) {
    const PlantCase& c = GetParam();

    std::unique_ptr<IPlant> plant;
    if (c.plantId == 1) {
        plant = makeLinearPlant(0.9, 0.02, 0.08, kDt);
    } else if (c.plantId == 2) {
        plant = makeSaturationPlant(0.9, 0.1, 0.0, 100.0, kDt);
    } else {
        plant = makeDifferentialPlant(0.02, kDt);
    }

    PidParams p;
    p.kp = c.kp;
    p.ki = c.ki;
    p.kd = c.kd;
    p.dt = kDt;
    p.uMin = 0.0;
    p.uMax = 100.0;
    PidController pid(p);

    const LoopResult r = runControlLoop(*plant, pid, 50.0, untilSteady(0.05, 5000));

    EXPECT_TRUE(r.settled) << plant->name();
    EXPECT_FALSE(r.diverged) << plant->name();
}

INSTANTIATE_TEST_SUITE_P(
    LabOnePlants,
    PlantSwitchingTest,
    ::testing::Values(
        PlantCase{1, 2.5, 2.5, 0.2},
        PlantCase{2, 2.0, 2.0, 0.0},
        PlantCase{3, 2.0, 2.0, 0.2}
    )
);

TEST(UnstableLoopTest, TooHighGainMakesLoopDiverge) {
    // Кп выше критического (Ku ~ 8.77 для этого объекта): колебания нарастают
    const auto plant = makeLinearPlant(0.9, 0.02, 0.08, kDt);
    PidParams p;
    p.kp = 12.0;
    p.dt = kDt;
    PidController pid(p);

    const LoopResult r = runControlLoop(*plant, pid, 1.0, fixedSteps(300));

    ASSERT_GT(r.size(), 100u);
    const std::size_t half = r.size() / 2;
    double early = 0.0;
    double late = 0.0;
    for (std::size_t k = 0; k < half; ++k) {
        early = std::max(early, std::fabs(r.error[k]));
        late = std::max(late, std::fabs(r.error[half + k]));
    }
    EXPECT_GT(late, 10.0 * early);
}

// ============================================================================
// Показатели качества
// ============================================================================

TEST(MetricsTest, ComputesOvershootRiseAndSettlingTime) {
    // w = 10; максимум 11 -> перерегулирование 10 %; 9.5 >= 90 % на шаге 2 -> 0.2 с;
    // допуск 2 % = 0.2: последний выход за допуск на шаге 4 -> установление 0.5 с
    const LoopResult r = makeResult(10.0, {0.0, 5.0, 9.5, 11.0, 10.5, 10.1, 10.0, 10.0, 10.0});
    const StepMetrics m = computeMetrics(r);

    EXPECT_NEAR(m.overshootPercent, 10.0, 1e-9);
    EXPECT_NEAR(m.riseTime, 0.2, 1e-12);
    EXPECT_NEAR(m.settlingTime, 0.5, 1e-12);
    EXPECT_NEAR(m.steadyStateError, 0.0, 1e-12);
}

TEST(MetricsTest, NoOvershootWhenMonotonic) {
    const LoopResult r = makeResult(10.0, {0.0, 4.0, 7.0, 9.0, 9.8, 10.0});

    EXPECT_DOUBLE_EQ(computeMetrics(r).overshootPercent, 0.0);
}

TEST(MetricsTest, NeverSettlingGivesNaN) {
    const LoopResult r = makeResult(10.0, {0.0, 5.0, 8.0, 8.0, 8.0});

    EXPECT_TRUE(std::isnan(computeMetrics(r).settlingTime));
    EXPECT_NEAR(computeMetrics(r).steadyStateError, 2.0, 1e-12);
}

TEST(MetricsTest, NeverRisingGivesNaN) {
    const LoopResult r = makeResult(10.0, {0.0, 1.0, 2.0, 3.0});

    EXPECT_TRUE(std::isnan(computeMetrics(r).riseTime));
}

TEST(MetricsTest, AlwaysInsideBandSettlesImmediately) {
    const LoopResult r = makeResult(10.0, {10.0, 10.1, 9.9, 10.0});

    EXPECT_DOUBLE_EQ(computeMetrics(r).settlingTime, 0.0);
}

TEST(MetricsTest, NegativeSetpointIsSymmetric) {
    const LoopResult positive = makeResult(10.0, {0.0, 5.0, 9.5, 11.0, 10.5, 10.1, 10.0});
    const LoopResult negative = makeResult(-10.0, {0.0, -5.0, -9.5, -11.0, -10.5, -10.1, -10.0});

    EXPECT_DOUBLE_EQ(computeMetrics(positive).overshootPercent, computeMetrics(negative).overshootPercent);
    EXPECT_DOUBLE_EQ(computeMetrics(positive).riseTime, computeMetrics(negative).riseTime);
    EXPECT_DOUBLE_EQ(computeMetrics(positive).settlingTime, computeMetrics(negative).settlingTime);
}

TEST(MetricsTest, RejectsInvalidArguments) {
    EXPECT_THROW(computeMetrics(LoopResult{}), std::invalid_argument);
    EXPECT_THROW(computeMetrics(makeResult(0.0, {1.0, 2.0})), std::invalid_argument);
    EXPECT_THROW(computeMetrics(makeResult(10.0, {1.0, 2.0}), 0.0), std::invalid_argument);
}

// ============================================================================
// Табличный вывод и CSV
// ============================================================================

TEST(CsvExportTest, WritesHeaderAndAllRows) {
    const LoopResult r = makeResult(10.0, {0.0, 5.0, 9.5});
    const std::string name = "test_loop_tmp.csv";

    ASSERT_TRUE(writeCsv(name, r));

    std::ifstream file(name);
    std::string line;
    std::vector<std::string> lines;
    while (std::getline(file, line)) {
        lines.push_back(line);
    }
    file.close();
    std::remove(name.c_str());

    ASSERT_EQ(lines.size(), 4u);
    EXPECT_EQ(lines[0], "step,time,setpoint,output,control,error");
    EXPECT_EQ(lines[2], "1,0.100000,10.000000,5.000000,0.000000,5.000000");
}

TEST(CsvExportTest, ReturnsFalseWhenFileCannotBeCreated) {
    EXPECT_FALSE(writeCsv("no_such_directory/results.csv", makeResult(1.0, {0.0})));
}

TEST(PrintTableTest, PrintsHeaderAndRows) {
    const LoopResult r = makeResult(10.0, {0.0, 5.0, 9.5});
    std::ostringstream out;

    printTable(out, r, 10);

    const std::string text = out.str();
    EXPECT_NE(text.find("step"), std::string::npos);
    EXPECT_NE(text.find("setpoint"), std::string::npos);
    EXPECT_NE(text.find("9.5000"), std::string::npos);
    EXPECT_EQ(text.find("more rows"), std::string::npos);
}

TEST(PrintTableTest, TruncatesLongTables) {
    const LoopResult r = makeResult(10.0, {0.0, 1.0, 2.0, 3.0, 4.0});
    std::ostringstream out;

    printTable(out, r, 2);

    EXPECT_NE(out.str().find("3 more rows"), std::string::npos);
}
