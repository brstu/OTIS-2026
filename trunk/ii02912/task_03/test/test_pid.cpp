
/**
 * @file test_pid.cpp
 * @brief Модульные тесты (Google Test): модели, ПИД-регулятор, режимы симуляции.
 */

#include <gtest/gtest.h>

#include <array>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <tuple>

#include "Model.hpp"
#include "PidController.hpp"
#include "Simulation.hpp"

 // ---------- Модели ----------

TEST(Model110, ConstantInputGivesStaticGain) {
    DistributedControlModel m(0.7, 0.5, 0.3, 0.0);

    for (int i = 0; i < 200; ++i) {
        m.nextStep(1.0);
    }

    EXPECT_NEAR(m.y(), (0.5 + 0.3) / (1.0 - 0.7), 1e-6);
}

TEST(Model110, DelayedTermAppearsAfterTwoSteps) {
    DistributedControlModel m(0.0, 0.0, 1.0, 0.0);

    EXPECT_DOUBLE_EQ(m.nextStep(5.0), 0.0);
    EXPECT_DOUBLE_EQ(m.nextStep(0.0), 0.0);
    EXPECT_DOUBLE_EQ(m.nextStep(0.0), 5.0);
}

TEST(Model110, ResetClearsHistory) {
    DistributedControlModel m(0.5, 1.0, 1.0, 2.0);

    m.nextStep(3.0);
    m.nextStep(3.0);
    m.reset();

    EXPECT_DOUBLE_EQ(m.y(), 2.0);
    EXPECT_DOUBLE_EQ(m.nextStep(0.0), 1.0);
}

TEST(Model110, InitialInputHistoryIsUsedAndRestored) {
    DistributedControlModel m(0.0, 0.0, 1.0, 0.0, 4.0, 3.0);

    EXPECT_DOUBLE_EQ(m.nextStep(0.0), 3.0);
    EXPECT_DOUBLE_EQ(m.nextStep(0.0), 4.0);

    m.reset();

    EXPECT_DOUBLE_EQ(m.nextStep(0.0), 3.0);
}

TEST(Model22, SaturationLimitsInput) {
    SaturationModel m(0.0, 1.0, -1.0, 1.0, 0.0);

    EXPECT_DOUBLE_EQ(m.nextStep(10.0), 1.0);
    EXPECT_DOUBLE_EQ(m.nextStep(-10.0), -1.0);
    EXPECT_DOUBLE_EQ(m.nextStep(0.25), 0.25);
}

TEST(Model34, AutonomousMatchesExactSolution) {
    QuadraticDecayModel m(0.5, 0.001, 1.0);

    for (int i = 0; i < 1000; ++i) {
        m.nextStep(0.0);
    }

    EXPECT_NEAR(m.y(), m.exact(1.0), 1e-3);
}

TEST(Model34, ControlInputRaisesOutput) {
    QuadraticDecayModel m(0.01, 0.1, 0.0);

    EXPECT_NEAR(m.nextStep(10.0), 1.0, 1e-12);
}

TEST(PlantFactory, CreatesAllThreeAndRejectsUnknown) {
    EXPECT_NE(makePlant(1).model, nullptr);
    EXPECT_NE(makePlant(2).model, nullptr);
    EXPECT_NE(makePlant(3).model, nullptr);

    EXPECT_EQ(makePlant(0).model, nullptr);
    EXPECT_EQ(makePlant(4).model, nullptr);

    EXPECT_EQ(makePlant(1).model->name(), "Model_1_10_DistributedControl");
    EXPECT_EQ(makePlant(2).model->name(), "Model_2_2_Saturation");
    EXPECT_EQ(makePlant(3).model->name(), "Model_3_4_QuadraticDecay");
}

// ---------- ПИД-регулятор ----------

TEST(Pid, ProportionalOnlyEqualsKpTimesError) {
    PidController pid(2.0, 0.0, 0.0, 1.0, -1000.0, 1000.0);

    EXPECT_DOUBLE_EQ(pid.compute(3.0), 6.0);
    EXPECT_DOUBLE_EQ(pid.compute(1.0), 2.0);
}

TEST(Pid, IntegralAccumulatesConstantError) {
    PidController pid(0.0, 0.5, 0.0, 2.0, -1000.0, 1000.0);

    EXPECT_DOUBLE_EQ(pid.compute(4.0), 4.0);
    EXPECT_DOUBLE_EQ(pid.compute(4.0), 8.0);
    EXPECT_DOUBLE_EQ(pid.compute(4.0), 12.0);
}

TEST(Pid, DerivativeUsesSecondDifference) {
    PidController pid(0.0, 0.0, 3.0, 1.0, -1000.0, 1000.0);

    EXPECT_DOUBLE_EQ(pid.compute(1.0), 3.0);
    EXPECT_DOUBLE_EQ(pid.compute(1.0), 0.0);
    EXPECT_DOUBLE_EQ(pid.compute(1.0), 0.0);
}

TEST(Pid, OutputIsClampedAndDoesNotWindUp) {
    PidController pid(0.0, 1.0, 0.0, 1.0, 0.0, 10.0);

    for (int i = 0; i < 100; ++i) {
        EXPECT_LE(pid.compute(5.0), 10.0);
    }

    EXPECT_DOUBLE_EQ(pid.u(), 10.0);
    EXPECT_DOUBLE_EQ(pid.compute(-5.0), 5.0);
}

TEST(Pid, SwapsReversedLimitsAndFixesBadDt) {
    PidController pid(1.0, 0.0, 0.0, -5.0, 10.0, 0.0);

    EXPECT_DOUBLE_EQ(pid.uMin(), 0.0);
    EXPECT_DOUBLE_EQ(pid.uMax(), 10.0);
    EXPECT_DOUBLE_EQ(pid.dt(), 1.0);
}

TEST(Pid, ResetForgetsHistory) {
    PidController pid(1.0, 1.0, 0.0, 1.0, -100.0, 100.0);

    pid.compute(5.0);
    pid.reset();

    EXPECT_DOUBLE_EQ(pid.u(), 0.0);
    EXPECT_DOUBLE_EQ(pid.compute(2.0), 1.0 * 2.0 + 1.0 * 2.0);
}

// ---------- Симуляция ----------

TEST(SimulationModeA, ProducesNPlusOneRows) {
    auto plant = makePlant(1);

    PidController pid(0.8, 0.2, 0.1, 1.0, plant.uMin, plant.uMax);

    SimConfig cfg;
    cfg.mode = SimMode::FixedSteps;
    cfg.n = 25;

    const SimResult result = simulate(*plant.model, pid, 40.0, cfg);

    ASSERT_EQ(result.samples.size(), 26u);
    EXPECT_EQ(result.samples.front().tau, 0);
    EXPECT_EQ(result.samples.back().tau, 25);
    EXPECT_DOUBLE_EQ(result.samples.front().y, 0.0);
    EXPECT_DOUBLE_EQ(result.samples.front().e, 40.0);
}

TEST(SimulationModeB, StopsWhenErrorWithinEps) {
    auto plant = makePlant(2);

    PidController pid(1.0, 0.4, 0.1, 1.0, plant.uMin, plant.uMax);

    SimConfig cfg;
    cfg.mode = SimMode::UntilSettled;
    cfg.eps = 0.05;

    const SimResult result = simulate(*plant.model, pid, 40.0, cfg);

    ASSERT_TRUE(result.settled);
    EXPECT_LE(std::fabs(result.samples.back().e), 0.05);
    EXPECT_EQ(result.samples.back().tau, result.settleStep);

    for (std::size_t i = 0; i + 1 < result.samples.size(); ++i) {
        EXPECT_GT(std::fabs(result.samples[i].e), 0.05);
    }
}

TEST(SimulationModeB, ReportsFailureWhenUnreachable) {
    auto plant = makePlant(2);

    PidController pid(1.0, 0.4, 0.1, 1.0, plant.uMin, plant.uMax);

    SimConfig cfg;
    cfg.mode = SimMode::UntilSettled;
    cfg.eps = 0.05;
    cfg.maxSteps = 300;

    const SimResult result = simulate(*plant.model, pid, 500.0, cfg);

    EXPECT_FALSE(result.settled);
    EXPECT_EQ(result.samples.size(), 301u);
}

TEST(SimulationModeB, HoldRequiresConsecutiveSteps) {
    auto plant = makePlant(1);

    PidController pid1(0.8, 0.2, 0.1, 1.0, plant.uMin, plant.uMax);
    PidController pid5(0.8, 0.2, 0.1, 1.0, plant.uMin, plant.uMax);

    SimConfig config1;
    config1.mode = SimMode::UntilSettled;
    config1.eps = 0.5;

    SimConfig config5 = config1;
    config5.hold = 5;

    const SimResult result1 =
        simulate(*plant.model, pid1, 40.0, config1);

    const SimResult result5 =
        simulate(*plant.model, pid5, 40.0, config5);

    ASSERT_TRUE(result1.settled);
    ASSERT_TRUE(result5.settled);

    EXPECT_GE(result5.settleStep, result1.settleStep + 4);
}

class ClosedLoop : public ::testing::TestWithParam<std::tuple<int, double>> {};

TEST_P(ClosedLoop, TunedPidReachesSetpointWithoutError) {
    const int id = std::get<0>(GetParam());
    const double w = std::get<1>(GetParam());

    auto plant = makePlant(id);

    const std::array<double, 4> kp = { 0.0, 0.8, 1.0, 2.0 };
    const std::array<double, 4> ki = { 0.0, 0.2, 0.4, 0.1 };
    const std::array<double, 4> kd = { 0.0, 0.1, 0.1, 0.0 };

    PidController pid(kp[id], ki[id], kd[id],
        1.0, plant.uMin, plant.uMax);

    SimConfig cfg;
    cfg.n = 300;

    const SimResult result = simulate(*plant.model, pid, w, cfg);

    EXPECT_NEAR(result.samples.back().y, w, 1e-3);

    for (const auto& sample : result.samples) {
        EXPECT_GE(sample.u, plant.uMin);
        EXPECT_LE(sample.u, plant.uMax);
    }
}

INSTANTIATE_TEST_SUITE_P(
    AllPlantsAndSetpoints,
    ClosedLoop,
    ::testing::Combine(
        ::testing::Values(1, 2, 3),
        ::testing::Values(20.0, 40.0, 60.0)
    )
);

TEST(Simulation, StartsFromInitialControl) {
    auto plant = makePlant(2);

    PidController pid(0.0, 0.0, 0.0, 1.0, plant.uMin, plant.uMax);

    SimConfig cfg;
    cfg.n = 1;
    cfg.u0 = 10.0;

    const SimResult result = simulate(*plant.model, pid, 40.0, cfg);

    EXPECT_DOUBLE_EQ(result.samples.front().u, 10.0);
}

// ---------- Показатели и вывод ----------

TEST(Metrics, DetectsOvershootAndSettling) {
    SimResult result;

    const std::array<double, 6> ys = {
        0.0, 5.0, 12.0, 10.5, 10.0, 10.0
    };

    for (std::size_t i = 0; i < ys.size(); ++i) {
        Sample sample;
        sample.tau = static_cast<int>(i);
        sample.w = 10.0;
        sample.y = ys[i];
        sample.e = 10.0 - ys[i];

        result.samples.push_back(sample);
    }

    const Metrics metrics = computeMetrics(result);

    EXPECT_NEAR(metrics.overshootPct, 20.0, 1e-9);
    EXPECT_NEAR(metrics.steadyError, 0.0, 1e-12);
    EXPECT_EQ(metrics.settlingTime, 4);
}

TEST(Metrics, EmptyResultIsSafe) {
    const Metrics metrics = computeMetrics(SimResult{});

    EXPECT_EQ(metrics.settlingTime, -1);
}

TEST(Output, TableAndCsvAreStrict) {
    SimResult result;

    Sample sample;
    sample.tau = 3;
    sample.w = 40;
    sample.y = 1.5;
    sample.e = 38.5;
    sample.u = 7.25;

    result.samples.push_back(sample);

    std::ostringstream os;
    printTable(os, result);

    EXPECT_NE(os.str().find("tau"), std::string::npos);
    EXPECT_NE(os.str().find("7.2500"), std::string::npos);

    const std::string path = "test_out_tmp.csv";

    ASSERT_TRUE(writeCsv(path, result));

    std::ifstream file(path);
    ASSERT_TRUE(file.is_open());

    std::string header;
    std::string row;

    std::getline(file, header);
    std::getline(file, row);

    EXPECT_EQ(header, "tau,w,y,e,u");
    EXPECT_EQ(row, "3,40.000000,1.500000,38.500000,7.250000");

    file.close();
    std::remove(path.c_str());
}
