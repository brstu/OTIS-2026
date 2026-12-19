/**
 * @file test_pid.cpp
 * @brief Модульные тесты (Google Test): модели, ПИД-регулятор, режимы симуляции.
 */
#include <gtest/gtest.h>

#include <cmath>
#include <sstream>

#include "Model.hpp"
#include "PidController.hpp"
#include "Simulation.hpp"

// ---------- Модели ----------

TEST(Model110, ConstantInputGivesStaticGain) {
    DistributedControlModel m(0.7, 0.5, 0.3, 0.0);
    for (int i = 0; i < 200; ++i) m.nextStep(1.0);
    EXPECT_NEAR(m.y(), (0.5 + 0.3) / (1.0 - 0.7), 1e-6);
}

TEST(Model110, DelayedTermAppearsAfterTwoSteps) {
    DistributedControlModel m(0.0, 0.0, 1.0, 0.0);
    EXPECT_DOUBLE_EQ(m.nextStep(5.0), 0.0);   // u(-2) = 0
    EXPECT_DOUBLE_EQ(m.nextStep(0.0), 0.0);   // u(-1) = 0
    EXPECT_DOUBLE_EQ(m.nextStep(0.0), 5.0);   // u(0) = 5
}

TEST(Model110, ResetClearsHistory) {
    DistributedControlModel m(0.5, 1.0, 1.0, 2.0);
    m.nextStep(3.0);
    m.nextStep(3.0);
    m.reset();
    EXPECT_DOUBLE_EQ(m.y(), 2.0);
    EXPECT_DOUBLE_EQ(m.nextStep(0.0), 1.0);   // 0.5*2, без остатков истории
}

TEST(Model22, SaturationLimitsInput) {
    SaturationModel m(0.0, 1.0, -1.0, 1.0, 0.0);
    EXPECT_DOUBLE_EQ(m.nextStep(10.0), 1.0);
    EXPECT_DOUBLE_EQ(m.nextStep(-10.0), -1.0);
    EXPECT_DOUBLE_EQ(m.nextStep(0.25), 0.25);
}

TEST(Model34, AutonomousMatchesExactSolution) {
    QuadraticDecayModel m(0.5, 0.001, 1.0);
    for (int i = 0; i < 1000; ++i) m.nextStep(0.0);   // t = 1
    EXPECT_NEAR(m.y(), m.exact(1.0), 1e-3);
}

TEST(Model34, ControlInputRaisesOutput) {
    QuadraticDecayModel m(0.01, 0.1, 0.0);
    EXPECT_NEAR(m.nextStep(10.0), 1.0, 1e-12);        // 0 + 0.1*(0 + 10)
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
    // Δu = Ki*e*dt = 0.5*4*2 = 4 на каждом шаге
    EXPECT_DOUBLE_EQ(pid.compute(4.0), 4.0);
    EXPECT_DOUBLE_EQ(pid.compute(4.0), 8.0);
    EXPECT_DOUBLE_EQ(pid.compute(4.0), 12.0);
}

TEST(Pid, DerivativeUsesSecondDifference) {
    PidController pid(0.0, 0.0, 3.0, 1.0, -1000.0, 1000.0);
    // k=0: e=1 -> Kd*(1-0+0)=3; k=1: e=1 -> Kd*(1-2+0)=-3; k=2: e=1 -> Kd*(1-2+1)=0
    EXPECT_DOUBLE_EQ(pid.compute(1.0), 3.0);
    EXPECT_DOUBLE_EQ(pid.compute(1.0), 0.0);
    EXPECT_DOUBLE_EQ(pid.compute(1.0), 0.0);
}

TEST(Pid, OutputIsClampedAndDoesNotWindUp) {
    PidController pid(0.0, 1.0, 0.0, 1.0, 0.0, 10.0);
    for (int i = 0; i < 100; ++i) EXPECT_LE(pid.compute(5.0), 10.0);
    EXPECT_DOUBLE_EQ(pid.u(), 10.0);
    // ошибка сменила знак: без накопления сверх предела выход сразу начинает падать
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
    const SimResult r = simulate(*plant.model, pid, 40.0, cfg);
    ASSERT_EQ(r.samples.size(), 26u);
    EXPECT_EQ(r.samples.front().tau, 0);
    EXPECT_EQ(r.samples.back().tau, 25);
    EXPECT_DOUBLE_EQ(r.samples.front().y, 0.0);
    EXPECT_DOUBLE_EQ(r.samples.front().e, 40.0);
}

TEST(SimulationModeB, StopsWhenErrorWithinEps) {
    auto plant = makePlant(2);
    PidController pid(1.0, 0.4, 0.1, 1.0, plant.uMin, plant.uMax);
    SimConfig cfg;
    cfg.mode = SimMode::UntilSettled;
    cfg.eps = 0.05;
    const SimResult r = simulate(*plant.model, pid, 40.0, cfg);
    ASSERT_TRUE(r.settled);
    EXPECT_LE(std::fabs(r.samples.back().e), 0.05);
    EXPECT_EQ(r.samples.back().tau, r.settleStep);
    for (size_t i = 0; i + 1 < r.samples.size(); ++i) {
        EXPECT_GT(std::fabs(r.samples[i].e), 0.05);
    }
}

TEST(SimulationModeB, ReportsFailureWhenUnreachable) {
    auto plant = makePlant(2);                       // y_max = 0.5*50/0.2 = 125
    PidController pid(1.0, 0.4, 0.1, 1.0, plant.uMin, plant.uMax);
    SimConfig cfg;
    cfg.mode = SimMode::UntilSettled;
    cfg.eps = 0.05;
    cfg.maxSteps = 300;
    const SimResult r = simulate(*plant.model, pid, 500.0, cfg);
    EXPECT_FALSE(r.settled);
    EXPECT_EQ(r.samples.size(), 301u);
}

TEST(SimulationModeB, HoldRequiresConsecutiveSteps) {
    auto plant = makePlant(1);
    PidController pid1(0.8, 0.2, 0.1, 1.0, plant.uMin, plant.uMax);
    PidController pid5(0.8, 0.2, 0.1, 1.0, plant.uMin, plant.uMax);
    SimConfig a;
    a.mode = SimMode::UntilSettled;
    a.eps = 0.5;
    SimConfig b = a;
    b.hold = 5;
    const SimResult r1 = simulate(*plant.model, pid1, 40.0, a);
    const SimResult r5 = simulate(*plant.model, pid5, 40.0, b);
    ASSERT_TRUE(r1.settled);
    ASSERT_TRUE(r5.settled);
    EXPECT_GE(r5.settleStep, r1.settleStep + 4);
}

class ClosedLoop : public ::testing::TestWithParam<std::tuple<int, double>> {};

TEST_P(ClosedLoop, TunedPidReachesSetpointWithoutError) {
    const int id = std::get<0>(GetParam());
    const double w = std::get<1>(GetParam());
    auto plant = makePlant(id);
    const double kp[] = {0.0, 0.8, 1.0, 2.0};
    const double ki[] = {0.0, 0.2, 0.4, 0.1};
    const double kd[] = {0.0, 0.1, 0.1, 0.0};
    PidController pid(kp[id], ki[id], kd[id], 1.0, plant.uMin, plant.uMax);
    SimConfig cfg;
    cfg.n = 300;
    const SimResult r = simulate(*plant.model, pid, w, cfg);
    EXPECT_NEAR(r.samples.back().y, w, 1e-3);
    for (const auto& s : r.samples) {
        EXPECT_GE(s.u, plant.uMin);
        EXPECT_LE(s.u, plant.uMax);
    }
}

INSTANTIATE_TEST_SUITE_P(AllPlantsAndSetpoints, ClosedLoop,
    ::testing::Combine(::testing::Values(1, 2, 3), ::testing::Values(20.0, 40.0, 60.0)));

// ---------- Показатели и вывод ----------

TEST(Metrics, DetectsOvershootAndSettling) {
    SimResult r;
    const double ys[] = {0.0, 5.0, 12.0, 10.5, 10.0, 10.0};
    for (int i = 0; i < 6; ++i) {
        Sample s;
        s.tau = i; s.w = 10.0; s.y = ys[i]; s.e = 10.0 - ys[i];
        r.samples.push_back(s);
    }
    const Metrics m = computeMetrics(r);
    EXPECT_NEAR(m.overshootPct, 20.0, 1e-9);
    EXPECT_NEAR(m.steadyError, 0.0, 1e-12);
    EXPECT_EQ(m.settlingTime, 4);
}

TEST(Metrics, EmptyResultIsSafe) {
    const Metrics m = computeMetrics(SimResult{});
    EXPECT_EQ(m.settlingTime, -1);
}

TEST(Output, TableAndCsvAreStrict) {
    SimResult r;
    Sample s; s.tau = 3; s.w = 40; s.y = 1.5; s.e = 38.5; s.u = 7.25;
    r.samples.push_back(s);
    std::ostringstream os;
    printTable(os, r);
    EXPECT_NE(os.str().find("tau"), std::string::npos);
    EXPECT_NE(os.str().find("7.2500"), std::string::npos);

    const std::string path = "test_out_tmp.csv";
    ASSERT_TRUE(writeCsv(path, r));
    std::ifstream f(path);
    std::string h, row;
    std::getline(f, h);
    std::getline(f, row);
    EXPECT_EQ(h, "tau,w,y,e,u");
    EXPECT_EQ(row, "3,40.000000,1.500000,38.500000,7.250000");
    f.close();
    std::remove(path.c_str());
}
