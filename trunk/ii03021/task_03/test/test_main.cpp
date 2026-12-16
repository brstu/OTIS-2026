/**
 * @file test_main.cpp
 * @brief Модульные тесты (Google Test) для объектов, ПИД-регулятора, симуляции и CLI.
 */
#include <gtest/gtest.h>

#include <array>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <stdexcept>

#include "cli.hpp"
#include "pid.hpp"
#include "interactive.hpp"
#include "plot.hpp"
#include "plant.hpp"
#include "simulation.hpp"

using namespace pidlab;

// ---------------- Plants ----------------
TEST(DelayedLinearPlant, RejectsDelayLessThanOne) {
    EXPECT_THROW(DelayedLinearPlant(0.9, 0.1, 0), std::invalid_argument);
}

TEST(DelayedLinearPlant, ControlArrivesAfterDelay) {
    DelayedLinearPlant p(0.9, 0.1, 2);
    p.reset(0.0);
    EXPECT_DOUBLE_EQ(p.step(10.0), 0.0);  // tau=0: u_{-2} = 0
    EXPECT_DOUBLE_EQ(p.step(20.0), 0.0);  // tau=1: u_{-1} = 0
    EXPECT_DOUBLE_EQ(p.step(30.0), 1.0);  // tau=2: 0.1 * u_0
    EXPECT_DOUBLE_EQ(p.step(40.0), 0.9 * 1.0 + 0.1 * 20.0);  // tau=3: u_1
}

TEST(DelayedLinearPlant, ConvergesToGainTimesInput) {
    DelayedLinearPlant p(0.9, 0.1, 3);
    p.reset(0.0);
    for (int i = 0; i < 600; ++i) p.step(30.0);
    EXPECT_NEAR(p.output(), 30.0, 1e-6);
}

TEST(DelayedLinearPlant, ResetClearsHistory) {
    DelayedLinearPlant p(0.5, 1.0, 1);
    p.step(8.0);
    p.step(8.0);
    p.reset(0.0);
    EXPECT_DOUBLE_EQ(p.step(5.0), 0.0);  // история очищена
}

TEST(LogCosPlant, MatchesFormula) {
    LogCosPlant p(0.03, 7.0);
    p.reset(1.0);
    EXPECT_NEAR(p.step(3.0), 0.03 * 1.0 * std::cos(1.0) + 7.0 * std::log1p(3.0), 1e-12);
}

TEST(LogCosPlant, UsesAbsoluteValueOfControl) {
    LogCosPlant p1(0.03, 7.0);
    LogCosPlant p2(0.03, 7.0);
    p1.reset(0.0);
    p2.reset(0.0);
    EXPECT_DOUBLE_EQ(p1.step(4.0), p2.step(-4.0));
}

TEST(CubicOdePlant, RejectsNonPositiveStep) {
    EXPECT_THROW(CubicOdePlant(-1e-4, 0.5, 0.0), std::invalid_argument);
}

TEST(CubicOdePlant, EulerStepMatchesFormula) {
    CubicOdePlant p(-0.001, 0.5, 0.5);
    p.reset(10.0);
    EXPECT_NEAR(p.step(4.0), 10.0 + 0.5 * (-0.001 * 1000.0 + 0.5 * 4.0), 1e-12);
}

TEST(CubicOdePlant, ReachesEquilibrium) {
    // a*y^3 + b*u = 0  ->  y = (b*u/|a|)^(1/3) = 30 при u = 5.4
    CubicOdePlant p(-1e-4, 0.5, 1.0);
    p.reset(0.0);
    for (int i = 0; i < 500; ++i) p.step(5.4);
    EXPECT_NEAR(p.output(), 30.0, 1e-3);
}

TEST(PlantFactory, CreatesAllTypes) {
    EXPECT_EQ(makePlant(PlantType::Linear)->name(), "linear 1.2");
    EXPECT_EQ(makePlant(PlantType::Nonlinear)->name(), "nonlinear 2.4");
    EXPECT_EQ(makePlant(PlantType::Ode)->name(), "differential 3.6");
}

TEST(PlantFactory, OverridesChangeBehaviour) {
    PlantOverrides ov;
    ov.a = 0.0;
    ov.b = 1.0;
    ov.delay = 1;
    auto p = makePlant(PlantType::Linear, 1.0, ov);
    p->reset(0.0);
    p->step(7.0);
    EXPECT_DOUBLE_EQ(p->step(0.0), 7.0);
}

TEST(PlantFactory, ParseNames) {
    PlantType t;
    EXPECT_TRUE(parsePlantType("ode", t));
    EXPECT_EQ(t, PlantType::Ode);
    EXPECT_FALSE(parsePlantType("foo", t));
}

// ---------------- PID ----------------
TEST(Pid, ProportionalOnly) {
    PidController pid({2.0, 0.0, 0.0, 1.0, -1e9, 1e9});
    EXPECT_DOUBLE_EQ(pid.compute(5.0), 10.0);
    EXPECT_DOUBLE_EQ(pid.compute(5.0), 10.0);  // e не меняется -> u не меняется
}

TEST(Pid, IntegralAccumulates) {
    PidController pid({0.0, 0.5, 0.0, 2.0, -1e9, 1e9});
    EXPECT_DOUBLE_EQ(pid.compute(3.0), 3.0);  // 0.5*3*2
    EXPECT_DOUBLE_EQ(pid.compute(3.0), 6.0);
}

TEST(Pid, DerivativeUsesSecondDifference) {
    PidController pid({0.0, 0.0, 4.0, 2.0, -1e9, 1e9});
    // du = 4/2 * (e - 2 e1 + e2)
    EXPECT_DOUBLE_EQ(pid.compute(1.0), 2.0);   // e=1,e1=0,e2=0 -> 2*1
    EXPECT_DOUBLE_EQ(pid.compute(3.0), 2.0 + 2.0 * (3.0 - 2.0 + 0.0));
}

TEST(Pid, FullFormulaMatchesManualCalc) {
    PidParams p{1.0, 0.1, 0.5, 1.0, -1e9, 1e9};
    PidController pid(p);
    double u = 0.0;
    double e1 = 0.0;
    double e2 = 0.0;
    for (double e : {10.0, 7.0, 4.0, 2.0}) {
        u += p.kp * (e - e1) + p.ki * e * p.dt + p.kd / p.dt * (e - 2 * e1 + e2);
        EXPECT_NEAR(pid.compute(e), u, 1e-12);
        e2 = e1;
        e1 = e;
    }
}

TEST(Pid, OutputIsClamped) {
    PidController pid({100.0, 0.0, 0.0, 1.0, 0.0, 100.0});
    EXPECT_DOUBLE_EQ(pid.compute(50.0), 100.0);
    EXPECT_DOUBLE_EQ(pid.compute(-50.0 * 100), 0.0);
}

TEST(Pid, AntiWindupRecoversQuickly) {
    // Длительное насыщение не должно накапливать «долг» интеграла.
    PidController pid({0.0, 1.0, 0.0, 1.0, 0.0, 10.0});
    for (int i = 0; i < 100; ++i) pid.compute(100.0);
    EXPECT_DOUBLE_EQ(pid.output(), 10.0);
    pid.compute(-5.0);
    EXPECT_DOUBLE_EQ(pid.output(), 5.0);
}

TEST(Pid, ResetClearsState) {
    PidController pid({1.0, 1.0, 1.0, 1.0, -1e9, 1e9});
    pid.compute(5.0);
    pid.reset();
    EXPECT_DOUBLE_EQ(pid.output(), 0.0);
}

// ---------------- Simulation ----------------
namespace {
SimResult runLinear(const SimConfig& cfg, const PidParams& pp) {
    DelayedLinearPlant plant;
    PidController pid(pp);
    return runSimulation(plant, pid, cfg);
}
}  // namespace

TEST(Simulation, ModeAProducesExactlyNRows) {
    SimConfig cfg;
    cfg.mode = SimMode::FixedSteps;
    cfg.steps = 37;
    auto res = runLinear(cfg, {1.0, 0.1, 0.0, 1.0, 0.0, 100.0});
    EXPECT_EQ(res.rows.size(), 37u);
    EXPECT_EQ(res.rows.front().k, 0u);
    EXPECT_DOUBLE_EQ(res.rows.front().y, cfg.y0);
}

TEST(Simulation, ModeBStopsWhenErrorWithinEpsilon) {
    SimConfig cfg;
    cfg.mode = SimMode::UntilSettled;
    cfg.epsilon = 0.05;
    cfg.holdSteps = 3;
    cfg.setpoint = 40.0;
    auto res = runLinear(cfg, {1.0, 0.1, 0.0, 1.0, 0.0, 100.0});
    ASSERT_TRUE(res.settled);
    for (std::size_t i = res.rows.size() - 3; i < res.rows.size(); ++i)
        EXPECT_LE(std::fabs(res.rows[i].e), cfg.epsilon);
}

TEST(Simulation, ModeBReportsFailureAtMaxSteps) {
    SimConfig cfg;
    cfg.mode = SimMode::UntilSettled;
    cfg.epsilon = 1e-9;
    cfg.maxSteps = 20;
    cfg.setpoint = 50.0;
    // P-регулятор с малым Kp имеет статическую ошибку -> допуск недостижим
    auto res = runLinear(cfg, {0.5, 0.0, 0.0, 1.0, 0.0, 100.0});
    EXPECT_FALSE(res.settled);
    EXPECT_EQ(res.rows.size(), 20u);
}

TEST(Simulation, IntegralActionRemovesSteadyStateError) {
    SimConfig cfg;
    cfg.steps = 400;
    cfg.setpoint = 60.0;
    auto res = runLinear(cfg, {1.0, 0.1, 0.0, 1.0, 0.0, 100.0});
    EXPECT_NEAR(res.rows.back().y, 60.0, 1e-3);
}

TEST(Simulation, WorksWithAllPlantsUsingTunedGains) {
    struct Case { PlantType type; PidParams pid; };
    const std::array<Case, 3> cases{{
        {PlantType::Linear, {1.5, 0.15, 3.0, 1.0, 0.0, 100.0}},
        {PlantType::Nonlinear, {0.1, 0.2, 0.0, 1.0, 0.0, 100.0}},
        {PlantType::Ode, {1.0, 0.05, 0.2, 1.0, 0.0, 100.0}},
    }};
    for (const auto& c : cases) {
        auto plant = makePlant(c.type);
        PidController pid(c.pid);
        SimConfig cfg;
        cfg.steps = 400;
        cfg.setpoint = 20.0;
        auto res = runSimulation(*plant, pid, cfg);
        EXPECT_NEAR(res.rows.back().y, 20.0, 0.05) << plant->name();
    }
}

TEST(Simulation, MetricsOvershootAndSettling) {
    SimResult r;
    auto sampleY = [](int k) {
        if (k < 3) return 10.0 * k;
        if (k == 3) return 55.0;
        return 50.0;
    };
    for (int k = 0; k < 10; ++k) {
        const double y = sampleY(k);
        r.rows.push_back({static_cast<std::size_t>(k), double(k), 50.0, y, 50.0 - y, 0.0});
    }
    Metrics m = computeMetrics(r, 50.0);
    EXPECT_NEAR(m.overshootPercent, 10.0, 1e-9);
    EXPECT_NEAR(m.settlingTime, 4.0, 1e-9);
    EXPECT_NEAR(m.steadyStateError, 0.0, 1e-9);
}

TEST(Simulation, TableHasHeaderAndRows) {
    SimConfig cfg;
    cfg.steps = 3;
    auto res = runLinear(cfg, {1.0, 0.0, 0.0, 1.0, 0.0, 100.0});
    const std::string t = formatTable(res);
    int lines = 0;
    for (char c : t) {
        if (c == '\n') ++lines;
    }
    EXPECT_EQ(lines, 2 + 3);
    EXPECT_NE(t.find("|"), std::string::npos);
}

TEST(Simulation, CsvExport) {
    SimConfig cfg;
    cfg.steps = 4;
    auto res = runLinear(cfg, {1.0, 0.1, 0.0, 1.0, 0.0, 100.0});
    const std::string path = "test_out.csv";
    ASSERT_TRUE(writeCsv(res, path));
    std::ifstream f(path);
    std::string line;
    std::getline(f, line);
    EXPECT_EQ(line, "k,t,w,y,e,u");
    int n = 0;
    while (std::getline(f, line)) ++n;
    EXPECT_EQ(n, 4);
    f.close();
    std::remove(path.c_str());
    EXPECT_FALSE(writeCsv(res, "/nonexistent_dir_xyz/out.csv"));
}

// ---------------- CLI ----------------
TEST(Cli, NoArgsMeansInteractive) {
    CliOptions o;
    std::string err;
    EXPECT_TRUE(parseArgs({}, o, err));
    EXPECT_TRUE(o.interactive);
}

TEST(Cli, ParsesFullCommandLine) {
    CliOptions o;
    std::string err;
    ASSERT_TRUE(parseArgs({"--plant", "ode", "--mode", "B", "--eps", "0.5", "--sp", "70", "--kp", "2",
                           "--ki", "0.3", "--kd", "1", "--dt", "0.5", "--csv", "a.csv", "--quiet", "--a", "0.8",
                           "--b", "0.2", "--delay", "3"},
                          o, err))
        << err;
    EXPECT_EQ(o.plant, PlantType::Ode);
    EXPECT_EQ(o.sim.mode, SimMode::UntilSettled);
    EXPECT_DOUBLE_EQ(o.sim.epsilon, 0.5);
    EXPECT_DOUBLE_EQ(o.sim.setpoint, 70.0);
    EXPECT_DOUBLE_EQ(o.pid.kp, 2.0);
    EXPECT_DOUBLE_EQ(o.pid.ki, 0.3);
    EXPECT_DOUBLE_EQ(o.pid.kd, 1.0);
    EXPECT_DOUBLE_EQ(o.pid.dt, 0.5);
    EXPECT_DOUBLE_EQ(o.sim.dt, 0.5);
    EXPECT_EQ(o.csvPath, "a.csv");
    EXPECT_TRUE(o.quiet);
    EXPECT_DOUBLE_EQ(*o.plantOv.a, 0.8);
    EXPECT_DOUBLE_EQ(*o.plantOv.b, 0.2);
    EXPECT_EQ(*o.plantOv.delay, 3);
}

TEST(Cli, RejectsBadInput) {
    CliOptions o;
    std::string err;
    EXPECT_FALSE(parseArgs({"--plant", "xyz"}, o, err));
    EXPECT_FALSE(parseArgs({"--mode", "C"}, o, err));
    EXPECT_FALSE(parseArgs({"--kp"}, o, err));
    EXPECT_FALSE(parseArgs({"--kp", "abc"}, o, err));
    EXPECT_FALSE(parseArgs({"--dt", "0"}, o, err));
    EXPECT_FALSE(parseArgs({"--delay", "0"}, o, err));
    EXPECT_FALSE(parseArgs({"--bogus", "1"}, o, err));
    EXPECT_FALSE(parseArgs({"--umin", "10", "--umax", "5"}, o, err));
}

// ---------------- Plot ----------------
TEST(Plot, SvgContainsSeriesAndTitle) {
    SimConfig cfg;
    cfg.steps = 20;
    auto res = runLinear(cfg, {1.0, 0.1, 0.0, 1.0, 0.0, 100.0});
    const std::string svg = renderSvg(res, "My title");
    EXPECT_NE(svg.find("<svg"), std::string::npos);
    EXPECT_NE(svg.find("My title"), std::string::npos);
    EXPECT_NE(svg.find("<polyline"), std::string::npos);
    EXPECT_EQ(svg.find("nan"), std::string::npos);
}

TEST(Plot, EmptyResultDoesNotCrash) {
    EXPECT_NE(renderSvg(SimResult{}, "t").find("No data"), std::string::npos);
}

TEST(Plot, WritesHtmlFile) {
    SimConfig cfg;
    cfg.steps = 5;
    auto res = runLinear(cfg, {1.0, 0.1, 0.0, 1.0, 0.0, 100.0});
    const std::string path = "test_plot.html";
    ASSERT_TRUE(writePlotHtml(res, "t", path));
    std::ifstream f(path);
    std::stringstream ss;
    ss << f.rdbuf();
    EXPECT_NE(ss.str().find("<html"), std::string::npos);
    f.close();
    std::remove(path.c_str());
    EXPECT_FALSE(writePlotHtml(res, "t", "/nonexistent_dir_xyz/p.html"));
}

TEST(Cli, PlotOptions) {
    CliOptions o;
    std::string err;
    ASSERT_TRUE(parseArgs({"--plot", "x.html", "--no-open"}, o, err));
    EXPECT_EQ(o.plotPath, "x.html");
    EXPECT_TRUE(o.noOpen);
    EXPECT_FALSE(o.noPlot);
    ASSERT_TRUE(parseArgs({"--no-plot"}, o, err));
    EXPECT_TRUE(o.noPlot);
}

// ---------------- Defaults & table step ----------------
TEST(Defaults, TunedGainsAppliedWhenNotGiven) {
    CliOptions o;
    std::string err;
    ASSERT_TRUE(parseArgs({"--plant", "nonlinear"}, o, err));
    EXPECT_DOUBLE_EQ(o.pid.kp, 0.1);
    EXPECT_DOUBLE_EQ(o.pid.ki, 0.2);
    EXPECT_DOUBLE_EQ(o.pid.kd, 0.0);
}

TEST(Defaults, ExplicitGainsAreKept) {
    CliOptions o;
    std::string err;
    ASSERT_TRUE(parseArgs({"--plant", "linear", "--kp", "7"}, o, err));
    EXPECT_DOUBLE_EQ(o.pid.kp, 7.0);
    EXPECT_DOUBLE_EQ(o.pid.ki, 0.15);  // не задан -> подобранное значение
}

TEST(Defaults, DefaultCoefficients) {
    EXPECT_EQ(defaultCoefficients(PlantType::Linear).delay, 2);
    EXPECT_DOUBLE_EQ(defaultCoefficients(PlantType::Nonlinear).b, 7.0);
    EXPECT_DOUBLE_EQ(defaultCoefficients(PlantType::Ode).a, -1e-4);
}

TEST(Defaults, TunedGainsReachSetpointOnAllPlants) {
    for (PlantType t : {PlantType::Linear, PlantType::Nonlinear, PlantType::Ode}) {
        CliOptions o;
        std::string err;
        ASSERT_TRUE(parseArgs({"--plant", t == PlantType::Linear ? "linear" : t == PlantType::Nonlinear ? "nonlinear" : "ode",
                               "--n", "300"}, o, err));
        auto plant = makePlant(o.plant, o.sim.dt, o.plantOv);
        PidController pid(o.pid);
        auto res = runSimulation(*plant, pid, o.sim);
        EXPECT_NEAR(res.rows.back().y, o.sim.setpoint, 0.05) << plant->name();
    }
}

TEST(Simulation, InitialTemperatureIsUsed) {
    SimConfig cfg;
    cfg.steps = 5;
    cfg.y0 = 12.5;
    auto res = runLinear(cfg, {1.0, 0.1, 0.0, 1.0, 0.0, 100.0});
    EXPECT_DOUBLE_EQ(res.rows.front().y, 12.5);
    EXPECT_DOUBLE_EQ(res.rows.front().e, cfg.setpoint - 12.5);
}

TEST(Simulation, TableStepSkipsRowsButKeepsLast) {
    SimConfig cfg;
    cfg.steps = 10;
    auto res = runLinear(cfg, {1.0, 0.1, 0.0, 1.0, 0.0, 100.0});
    const std::string t = formatTable(res, 4);
    int lines = 0;
    for (char c : t) {
        if (c == '\n') ++lines;
    }
    EXPECT_EQ(lines, 2 + 4);  // строки k = 0, 4, 8 и последняя k = 9
    EXPECT_NE(t.find("     9 |"), std::string::npos);
}

TEST(Cli, TableStepOption) {
    CliOptions o;
    std::string err;
    ASSERT_TRUE(parseArgs({"--table-step", "5"}, o, err));
    EXPECT_EQ(o.tableStep, 5u);
    EXPECT_FALSE(parseArgs({"--table-step", "0"}, o, err));
}

// ---------------- Interactive ----------------
TEST(Interactive, EnterKeepsDefaults) {
    CliOptions o;
    std::istringstream in(std::string(30, '\n'));
    std::ostringstream out;
    ASSERT_TRUE(runInteractiveSetup(in, out, o));
    EXPECT_EQ(o.plant, PlantType::Linear);
    EXPECT_EQ(o.sim.mode, SimMode::FixedSteps);
    EXPECT_EQ(o.sim.steps, 100u);
    EXPECT_DOUBLE_EQ(o.sim.setpoint, 20.0);
    EXPECT_DOUBLE_EQ(o.sim.y0, 0.0);
    EXPECT_DOUBLE_EQ(o.pid.kp, 1.5);
    EXPECT_FALSE(o.noPlot);
}

TEST(Interactive, ReadsAllValuesIncludingInitialTemperature) {
    CliOptions o;
    // модель 2, a, b, режим B, eps, w, y0, Kp, Ki, Kd, dt, umin, umax, шаг, график
    std::istringstream in("2\n0.05\n6\nB\n0.5\n25\n7.5\n0.2\n0.3\n0.1\n0.5\n-10\n90\n3\nn\n");
    std::ostringstream out;
    ASSERT_TRUE(runInteractiveSetup(in, out, o));
    EXPECT_EQ(o.plant, PlantType::Nonlinear);
    EXPECT_DOUBLE_EQ(*o.plantOv.a, 0.05);
    EXPECT_DOUBLE_EQ(*o.plantOv.b, 6.0);
    EXPECT_EQ(o.sim.mode, SimMode::UntilSettled);
    EXPECT_DOUBLE_EQ(o.sim.epsilon, 0.5);
    EXPECT_DOUBLE_EQ(o.sim.setpoint, 25.0);
    EXPECT_DOUBLE_EQ(o.sim.y0, 7.5);
    EXPECT_DOUBLE_EQ(o.pid.kp, 0.2);
    EXPECT_DOUBLE_EQ(o.pid.ki, 0.3);
    EXPECT_DOUBLE_EQ(o.pid.kd, 0.1);
    EXPECT_DOUBLE_EQ(o.pid.dt, 0.5);
    EXPECT_DOUBLE_EQ(o.sim.dt, 0.5);
    EXPECT_DOUBLE_EQ(o.pid.uMin, -10.0);
    EXPECT_DOUBLE_EQ(o.pid.uMax, 90.0);
    EXPECT_EQ(o.tableStep, 3u);
    EXPECT_TRUE(o.noPlot);
}

TEST(Interactive, InvalidInputIsAskedAgain) {
    CliOptions o;
    // модель "9" и "abc" неверны -> затем 3; дальше всё по умолчанию
    std::istringstream in("9\nabc\n3\n" + std::string(30, '\n'));
    std::ostringstream out;
    ASSERT_TRUE(runInteractiveSetup(in, out, o));
    EXPECT_EQ(o.plant, PlantType::Ode);
    EXPECT_NE(out.str().find("Invalid value"), std::string::npos);
}

TEST(Interactive, EofAbortsSetup) {
    CliOptions o;
    std::istringstream in("1\n");
    std::ostringstream out;
    EXPECT_FALSE(runInteractiveSetup(in, out, o));
}

TEST(Interactive, YesNo) {
    std::ostringstream out;
    std::istringstream a("y\n");
    std::istringstream b("\n");
    std::istringstream c("n\n");
    std::istringstream d("x\ny\n");
    EXPECT_TRUE(askYesNo(a, out, "?", false));
    EXPECT_FALSE(askYesNo(b, out, "?", false));
    EXPECT_FALSE(askYesNo(c, out, "?", true));
    EXPECT_TRUE(askYesNo(d, out, "?", false));
}
