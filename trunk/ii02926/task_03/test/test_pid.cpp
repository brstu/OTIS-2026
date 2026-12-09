/**
 * @file test_pid.cpp
 * @brief Модульные тесты ЛР №3: ПИД-регулятор, замкнутый контур и вывод.
 *
 * Эталонные числа - ручной расчёт для Model 1.7 (a = 0.5; b1 = 0.4; b2 = 0.2;
 * b3 = 0.1; статическое усиление g = (b1 + b2 + b3) / (1 - a) = 1.4) и ПИД
 * Kp = 0.5, Ki = 0.5, Kd = 0.2, dt = 1, w = 10:
 *  - такт 0: e = 10, du = 5 + 5 + 2 = 12, u = 12, y = 0.4 * 12 = 4.8;
 *  - такт 1: du = 0.5*(5.2-10) + 0.5*5.2 + 0.2*(5.2-20) = -2.76, u = 9.24;
 *  - контрольная точка установившегося режима: u* = w / g.
 */
#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "ClosedLoop.h"
#include "Model1_7.h"
#include "Model2_9.h"
#include "Model3_1.h"
#include "PidController.h"

namespace {

constexpr double kA = 0.5;
constexpr double kB1 = 0.4;
constexpr double kB2 = 0.2;
constexpr double kB3 = 0.1;
constexpr double kGain = (kB1 + kB2 + kB3) / (1.0 - kA);  // 1.4

/** @brief Параметры регулятора с пределами [-20; 20] и dt = 1. */
PidController::Config makeConfig(double kp, double ki, double kd) {
    PidController::Config cfg;
    cfg.kp = kp;
    cfg.ki = ki;
    cfg.kd = kd;
    cfg.dt = 1.0;
    cfg.uMin = -20.0;
    cfg.uMax = 20.0;
    return cfg;
}

/** @brief Рабочий ПИД из отчёта: 0.5 / 0.5 / 0.2. */
PidController::Config reportConfig() { return makeConfig(0.5, 0.5, 0.2); }

/** @brief Параметры симуляции в режиме А. */
SimParams modeA(double w, int n) {
    SimParams p;
    p.mode = SimMode::FixedSteps;
    p.setpoint = w;
    p.steps = n;
    return p;
}

/** @brief Параметры симуляции в режиме Б. */
SimParams modeB(double w, double eps) {
    SimParams p;
    p.mode = SimMode::UntilSettled;
    p.setpoint = w;
    p.eps = eps;
    return p;
}

}  // namespace

// ---------------------------------------------------------------- математика ПИД

TEST(PidMath, FirstStepIsDirectTerm) {
    PidController pid(reportConfig());
    // e = 10, история пуста: 0.5*10 + 0.5*10*1 + 0.2*10 = 12
    EXPECT_NEAR(pid.step(10.0, 0.0), 12.0, 1e-12);
}

TEST(PidMath, SecondStepUsesErrorHistory) {
    PidController pid(reportConfig());
    pid.step(10.0, 0.0);
    // e = 5.2: du = 0.5*(5.2-10) + 0.5*5.2 + 0.2*(5.2-20) = -2.76
    EXPECT_NEAR(pid.step(10.0, 4.8), 9.24, 1e-12);
}

TEST(PidMath, ProportionalOnlyEqualsKpTimesError) {
    PidController pid(makeConfig(0.5, 0.0, 0.0));
    EXPECT_NEAR(pid.step(10.0, 0.0), 5.0, 1e-12);
    EXPECT_NEAR(pid.step(10.0, 2.0), 4.0, 1e-12);  // u = Kp * e = 0.5 * 8
}

TEST(PidMath, DerivativeTermIsDividedByDt) {
    PidController::Config cfg = makeConfig(0.0, 0.0, 1.0);
    cfg.dt = 0.5;
    PidController pid(cfg);
    EXPECT_NEAR(pid.step(1.0, 0.0), 2.0, 1e-12);  // Kd / dt * e = 1 / 0.5
}

// ---------------------------------------------------------------- ограничения

TEST(PidClamp, RespectsActuatorLimitsInBothDirections) {
    PidController::Config cfg = makeConfig(100.0, 0.0, 0.0);
    cfg.uMin = -5.0;
    cfg.uMax = 5.0;
    PidController pid(cfg);
    EXPECT_DOUBLE_EQ(pid.step(50.0, 0.0), 5.0);   // 5000 обрезано до uMax
    EXPECT_DOUBLE_EQ(pid.step(50.0, 0.0), 5.0);   // du = 0, выход держится
    PidController low(cfg);
    EXPECT_DOUBLE_EQ(low.step(-50.0, 0.0), -5.0);  // обрезано до uMin
}

TEST(PidClamp, NoIntegralWindupAfterSaturation) {
    PidController::Config cfg = makeConfig(0.0, 1.0, 0.0);
    cfg.uMin = -5.0;
    cfg.uMax = 5.0;
    PidController pid(cfg);
    for (int i = 0; i < 10; ++i) {
        EXPECT_DOUBLE_EQ(pid.step(10.0, 0.0), 5.0);  // долго стоим на пределе
    }
    // Запоминается прижатое значение, поэтому разворот происходит сразу:
    // u = 5 + Ki * (-10) = -5. С накруткой память u_prev ушла бы далеко за предел.
    EXPECT_DOUBLE_EQ(pid.step(0.0, 10.0), -5.0);
    EXPECT_DOUBLE_EQ(pid.lastControl(), -5.0);
}

// ---------------------------------------------------------------- сброс и параметры

TEST(PidReset, RestoresInitialState) {
    PidController pid(reportConfig());
    pid.step(10.0, 0.0);
    pid.step(10.0, 4.8);
    pid.reset();
    EXPECT_DOUBLE_EQ(pid.lastControl(), 0.0);
    EXPECT_DOUBLE_EQ(pid.lastError(), 0.0);
    EXPECT_NEAR(pid.step(10.0, 0.0), 12.0, 1e-12);  // как у нового регулятора
}

TEST(PidConfig, InvalidParametersAreRejected) {
    PidController::Config cfg = reportConfig();
    EXPECT_TRUE(PidController::isValid(cfg));

    cfg = reportConfig();
    cfg.dt = 0.0;
    EXPECT_FALSE(PidController::isValid(cfg));
    EXPECT_THROW(PidController{cfg}, std::invalid_argument);

    cfg = reportConfig();
    cfg.uMin = 5.0;
    cfg.uMax = 5.0;
    EXPECT_FALSE(PidController::isValid(cfg));
    EXPECT_THROW(PidController{cfg}, std::invalid_argument);

    cfg = reportConfig();
    cfg.kp = std::numeric_limits<double>::quiet_NaN();
    EXPECT_FALSE(PidController::isValid(cfg));
    EXPECT_THROW(PidController{cfg}, std::invalid_argument);
}

TEST(PidNonFinite, NonFiniteMeasurementHoldsOutputAndHistory) {
    PidController pid(reportConfig());
    EXPECT_NEAR(pid.step(10.0, 0.0), 12.0, 1e-12);
    const double nan = std::numeric_limits<double>::quiet_NaN();
    EXPECT_NEAR(pid.step(10.0, nan), 12.0, 1e-12);  // выход удержан
    EXPECT_NEAR(pid.lastError(), 10.0, 1e-12);       // история не испорчена
    EXPECT_NEAR(pid.step(10.0, 4.8), 9.24, 1e-12);   // дальше как будто NaN не было
}

// ---------------------------------------------------------------- замкнутый контур

TEST(PidClosedLoop, FollowsHandCalculatedTrajectory) {
    Model1_7 plant(kA, kB1, kB2, kB3);
    PidController pid(reportConfig());
    const SimResult res = runClosedLoop(plant, pid, modeA(10.0, 5));

    const std::array<double, 5> expectedE{{10.0, 5.2, 1.504, -0.64192, -0.8302784}};
    const std::array<double, 5> expectedU{{12.0, 9.24, 8.3648, 7.280896, 7.16308992}};
    const std::array<double, 5> expectedY{{4.8, 8.496, 10.64192, 10.8302784, 10.573034368}};

    ASSERT_EQ(res.rows.size(), 5u);
    for (std::size_t t = 0; t < res.rows.size(); ++t) {
        EXPECT_EQ(res.rows[t].t, static_cast<int>(t));
        EXPECT_DOUBLE_EQ(res.rows[t].w, 10.0);
        EXPECT_NEAR(res.rows[t].e, expectedE[t], 1e-9) << "t=" << t;
        EXPECT_NEAR(res.rows[t].u, expectedU[t], 1e-9) << "t=" << t;
        EXPECT_NEAR(res.rows[t].y, expectedY[t], 1e-9) << "t=" << t;
    }
}

TEST(PidClosedLoop, OpenLoopWithControlPointReachesSetpoint) {
    // Контрольные точки u* = w / g: при постоянном u* объект выходит ровно на w.
    for (const double w : {5.0, 10.0, 20.0}) {
        Model1_7 plant(kA, kB1, kB2, kB3);
        const double uStar = w / kGain;
        double y = 0.0;
        for (int t = 0; t < 200; ++t) {
            y = plant.next(uStar);
        }
        EXPECT_NEAR(y, w, 1e-9) << "w=" << w;
    }
    EXPECT_NEAR(5.0 / kGain, 3.571428571, 1e-9);
    EXPECT_NEAR(10.0 / kGain, 7.142857143, 1e-9);
    EXPECT_NEAR(20.0 / kGain, 14.285714286, 1e-9);
}

TEST(PidClosedLoop, SteadyStateControlEqualsControlPoint) {
    for (const double w : {5.0, 10.0, 20.0}) {
        Model1_7 plant(kA, kB1, kB2, kB3);
        PidController pid(reportConfig());
        const SimResult res = runClosedLoop(plant, pid, modeA(w, 300));
        ASSERT_EQ(res.rows.size(), 300u);
        EXPECT_NEAR(res.rows.back().y, w, 1e-5) << "w=" << w;
        EXPECT_NEAR(res.rows.back().u, w / kGain, 1e-5) << "w=" << w;
    }
}

TEST(PidClosedLoop, StepByStepTuningMatchesReport) {
    Model1_7 plant(kA, kB1, kB2, kB3);

    // 1. П: статическая ошибка, y* = g*Kp / (1 + g*Kp) * w = 0.7 / 1.7 * 10
    PidController p(makeConfig(0.5, 0.0, 0.0));
    SimResult res = runClosedLoop(plant, p, modeA(10.0, 400));
    EXPECT_NEAR(res.rows.back().y, 7.0 / 17.0 * 10.0, 1e-6);

    // 2. ПИ: ошибки нет, перерегулирование: y_max = 11.664 (16.64 %)
    PidController pi(makeConfig(0.5, 0.5, 0.0));
    res = runClosedLoop(plant, pi, modeA(10.0, 60));
    double yMax = 0.0;
    for (const SimRow& r : res.rows) {
        yMax = std::max(yMax, r.y);
    }
    EXPECT_NEAR(yMax, 11.664, 1e-9);
    EXPECT_NEAR(res.rows.back().y, 10.0, 1e-4);

    // 3. ПИД: перерегулирование меньше: y_max = 10.8302784 (8.30 %)
    PidController pid(reportConfig());
    res = runClosedLoop(plant, pid, modeA(10.0, 60));
    yMax = 0.0;
    for (const SimRow& r : res.rows) {
        yMax = std::max(yMax, r.y);
    }
    EXPECT_NEAR(yMax, 10.8302784, 1e-9);
    EXPECT_NEAR(res.rows.back().y, 10.0, 1e-4);
}

// ---------------------------------------------------------------- режимы А и Б

TEST(SimulationModes, ModeAProducesExactlyNRowsAndIsRepeatable) {
    Model1_7 plant(kA, kB1, kB2, kB3);
    PidController pid(reportConfig());
    const SimResult first = runClosedLoop(plant, pid, modeA(10.0, 12));
    const SimResult second = runClosedLoop(plant, pid, modeA(10.0, 12));  // reset внутри
    ASSERT_EQ(first.rows.size(), 12u);
    ASSERT_EQ(second.rows.size(), 12u);
    EXPECT_FALSE(first.reached);
    EXPECT_FALSE(first.diverged);
    for (std::size_t t = 0; t < first.rows.size(); ++t) {
        EXPECT_DOUBLE_EQ(first.rows[t].y, second.rows[t].y);
        EXPECT_DOUBLE_EQ(first.rows[t].u, second.rows[t].u);
    }
}

TEST(SimulationModes, ModeBStopsWhenErrorIsBelowEps) {
    struct Case { double w; double eps; std::size_t rows; };
    const std::array<Case, 6> cases{{
        {5.0, 0.05, 9}, {10.0, 0.05, 9}, {20.0, 0.05, 11},
        {5.0, 0.01, 10}, {10.0, 0.01, 10}, {20.0, 0.01, 11}}};
    for (const Case& c : cases) {
        Model1_7 plant(kA, kB1, kB2, kB3);
        PidController pid(reportConfig());
        const SimResult res = runClosedLoop(plant, pid, modeB(c.w, c.eps));
        EXPECT_TRUE(res.reached) << "w=" << c.w << " eps=" << c.eps;
        ASSERT_EQ(res.rows.size(), c.rows) << "w=" << c.w << " eps=" << c.eps;
        EXPECT_LT(std::fabs(res.rows.back().e), c.eps);
        // До последней строки условие не выполнялось
        for (std::size_t i = 0; i + 1 < res.rows.size(); ++i) {
            EXPECT_GE(std::fabs(res.rows[i].e), c.eps);
        }
    }
}

TEST(SimulationModes, ModeBReportsWhenLimitIsReachedFirst) {
    Model1_7 plant(kA, kB1, kB2, kB3);
    PidController pid(makeConfig(0.5, 0.0, 0.0));  // П-регулятор: статическая ошибка 5.88
    SimParams p = modeB(10.0, 0.05);
    p.maxSteps = 50;
    const SimResult res = runClosedLoop(plant, pid, p);
    EXPECT_FALSE(res.reached);
    EXPECT_EQ(res.rows.size(), 50u);
    EXPECT_NE(describeResult(p, res).find("WARNING"), std::string::npos);
}

TEST(SimulationModes, InvalidParametersThrow) {
    Model1_7 plant(kA, kB1, kB2, kB3);
    PidController pid(reportConfig());
    const double nan = std::numeric_limits<double>::quiet_NaN();
    EXPECT_THROW(runClosedLoop(plant, pid, modeA(nan, 10)), std::invalid_argument);
    EXPECT_THROW(runClosedLoop(plant, pid, modeA(10.0, 0)), std::invalid_argument);
    EXPECT_THROW(runClosedLoop(plant, pid, modeB(10.0, 0.0)), std::invalid_argument);
    SimParams p = modeB(10.0, 0.1);
    p.maxSteps = 0;
    EXPECT_THROW(runClosedLoop(plant, pid, p), std::invalid_argument);
}

// ---------------------------------------------------------------- модели ЛР №2

TEST(PlantInterface, StabilityReportOfModel17) {
    const Model1_7 stable(0.5, kB1, kB2, kB3);
    EXPECT_TRUE(stable.isStable());
    EXPECT_TRUE(stable.stabilityWarning().empty());

    const Model1_7 unstable(1.2, kB1, kB2, kB3);
    EXPECT_FALSE(unstable.isStable());
    EXPECT_FALSE(unstable.stabilityWarning().empty());
}

TEST(PlantInterface, Model31IgnoresControlSoPidCannotChangeOutput) {
    // y_{t+1} = (1 - a*dt) * y_t, начальное состояние 1.0, управление игнорируется
    Model3_1 plantA(0.5, 0.01);
    Model3_1 plantB(0.5, 0.01);
    PidController weak(makeConfig(0.1, 0.0, 0.0));
    PidController strong(makeConfig(5.0, 1.0, 0.5));
    SimParams p = modeA(10.0, 6);
    p.initialOutput = 1.0;
    const SimResult a = runClosedLoop(plantA, weak, p);
    const SimResult b = runClosedLoop(plantB, strong, p);
    ASSERT_EQ(a.rows.size(), 6u);
    double expected = 1.0;
    for (std::size_t t = 0; t < a.rows.size(); ++t) {
        expected *= (1.0 - 0.5 * 0.01);
        EXPECT_NEAR(a.rows[t].y, expected, 1e-12);
        EXPECT_DOUBLE_EQ(a.rows[t].y, b.rows[t].y);
    }
}

TEST(PlantInterface, Model29IsDrivenByPid) {
    Model2_9 plant(0.5, 1.0);
    PidController pid(makeConfig(0.5, 0.5, 0.0));
    const SimResult res = runClosedLoop(plant, pid, modeA(2.0, 80));
    EXPECT_NEAR(res.rows.back().y, 2.0, 1e-3);
}

// ---------------------------------------------------------------- таблица и CSV

TEST(Output, TableHasStrictHeaderAndFormattedRows) {
    Model1_7 plant(kA, kB1, kB2, kB3);
    PidController pid(reportConfig());
    const SimResult res = runClosedLoop(plant, pid, modeA(10.0, 2));

    std::ostringstream out;
    out << std::scientific << std::setprecision(2);  // чужое форматирование
    printTable(out, res.rows);
    const std::string text = out.str();

    EXPECT_EQ(text.find("    t           w        e(t)        u(t)        y(t)\n"), 0u);
    EXPECT_NE(text.find(std::string(53, '-') + "\n"), std::string::npos);
    EXPECT_NE(text.find("    0     10.0000     10.0000     12.0000      4.8000\n"), std::string::npos);
    EXPECT_NE(text.find("    1     10.0000      5.2000      9.2400      8.4960\n"), std::string::npos);
    // Формат потока восстановлен
    EXPECT_TRUE(out.flags() & std::ios_base::scientific);
    EXPECT_EQ(out.precision(), 2);
}

TEST(Output, CsvRoundTrip) {
    Model1_7 plant(kA, kB1, kB2, kB3);
    PidController pid(reportConfig());
    const SimResult res = runClosedLoop(plant, pid, modeA(10.0, 3));

    const std::string path = "test_pid_tmp.csv";
    ASSERT_TRUE(saveCsv(path, res.rows));

    std::ifstream in(path);
    std::string header;
    std::string first;
    std::getline(in, header);
    std::getline(in, first);
    in.close();
    std::remove(path.c_str());

    EXPECT_EQ(header, "t;w;e;u;y");
    EXPECT_EQ(first, "0;10.000000;10.000000;12.000000;4.800000");
}

TEST(Output, CsvReturnsFalseForUnwritablePath) {
    const std::vector<SimRow> rows{SimRow{0, 1.0, 1.0, 1.0, 1.0}};
    EXPECT_FALSE(saveCsv("/nonexistent_root_dir_xyz/invalid/pid.csv", rows));
}

TEST(Output, DescribeResultCoversAllOutcomes) {
    SimResult res;
    res.rows.assign(9, SimRow{});
    res.rows.back().t = 8;

    res.reached = true;
    EXPECT_EQ(describeResult(modeB(10.0, 0.05), res),
              "Steady state reached: |e| < eps after 9 steps.");
    EXPECT_EQ(describeResult(modeA(10.0, 9), res), "Mode A finished: 9 steps.");

    res.reached = false;
    res.diverged = true;
    EXPECT_NE(describeResult(modeA(10.0, 9), res).find("not finite"), std::string::npos);
}
