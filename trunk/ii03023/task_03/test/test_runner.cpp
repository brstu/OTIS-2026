/**
 * @file test_runner.cpp
 * @brief unit tests for closed-loop runner modes and csv output.
 */

#include <gtest/gtest.h>
#include <cmath>
#include <fstream>
#include "plant_models.hpp"
#include "regulator.hpp"
#include "runner.hpp"

using namespace std;

TEST(RunnerSuite, FixedCountLinear1_6) {
    PlantParams p = {0.5, 0.2, 0.1, 0.4, 0.1, 0.0};
    PlantBase* plant = buildPlant(PlantKind::LINEAR_1_6, p);
    DiscretePID pid({0.8, 0.35, 0.05, 1.0}, {-100.0, 100.0, true});
    RunSettings cfg = {StopRule::BY_COUNT, 50, 0.01, 20.0, 1.0};

    TrajectoryData data = ControlLoopRunner::execute(plant, pid, cfg);
    EXPECT_EQ(data.length, 50);
    ASSERT_NE(data.rows, nullptr);
    EXPECT_NEAR(data.rows[data.length - 1].temp, 20.0, 0.2);

    ControlLoopRunner::release(data);
    EXPECT_EQ(data.rows, nullptr);
    delete plant;
}

TEST(RunnerSuite, ToleranceModeConverges) {
    PlantParams p = {0.5, 0.2, 0.1, 0.4, 0.1, 0.0};
    PlantBase* plant = buildPlant(PlantKind::LINEAR_1_6, p);
    DiscretePID pid({0.8, 0.35, 0.05, 1.0}, {-100.0, 100.0, true});
    RunSettings cfg = {StopRule::BY_TOLERANCE, 500, 0.05, 20.0, 1.0};

    TrajectoryData data = ControlLoopRunner::execute(plant, pid, cfg);
    EXPECT_TRUE(data.settled);
    EXPECT_LT(data.length, 500);
    EXPECT_LE(fabs(data.rows[data.length - 1].err), 0.05);

    ControlLoopRunner::release(data);
    delete plant;
}

TEST(RunnerSuite, NonlinearAndDecayPlantsSettle) {
    PlantParams p2 = {0.7, 0.0, 0.0, 0.6, 0.1, 0.0};
    PlantBase* m2 = buildPlant(PlantKind::NONLINEAR_2_10, p2);
    DiscretePID pid2({1.1, 0.45, 0.05, 1.0}, {-50.0, 50.0, true});
    RunSettings cfg2 = {StopRule::BY_TOLERANCE, 400, 0.05, 1.2, 1.0};

    TrajectoryData d2 = ControlLoopRunner::execute(m2, pid2, cfg2);
    EXPECT_TRUE(d2.settled);
    ControlLoopRunner::release(d2);
    delete m2;

    PlantParams p3 = {0.01, 0.0, 0.0, 0.0, 0.1, 0.0};
    PlantBase* m3 = buildPlant(PlantKind::DECAY_3_4, p3);
    DiscretePID pid3({0.45, 0.25, 0.02, 1.0}, {-50.0, 50.0, true});
    RunSettings cfg3 = {StopRule::BY_TOLERANCE, 400, 0.05, 15.0, 1.0};

    TrajectoryData d3 = ControlLoopRunner::execute(m3, pid3, cfg3);
    EXPECT_TRUE(d3.settled);
    ControlLoopRunner::release(d3);
    delete m3;
}

TEST(RunnerSuite, SummaryAndCsvExport) {
    PlantParams p = {0.5, 0.2, 0.1, 0.4, 0.1, 0.0};
    PlantBase* plant = buildPlant(PlantKind::LINEAR_1_6, p);
    DiscretePID pid({0.8, 0.35, 0.05, 1.0}, {-100.0, 100.0, true});
    RunSettings cfg = {StopRule::BY_COUNT, 5, 0.01, 10.0, 1.0};

    testing::internal::CaptureStdout();
    ControlLoopRunner::renderSummary(cfg, plant, pid, p);
    string summary = testing::internal::GetCapturedStdout();
    EXPECT_NE(summary.find("Model 1.6"), string::npos);
    EXPECT_NE(summary.find("Anti-windup"), string::npos);

    TrajectoryData data = ControlLoopRunner::execute(plant, pid, cfg);
    string fname = "tmp_runner_test.csv";
    EXPECT_TRUE(ControlLoopRunner::writeCsv(data, fname, plant->title()));
    ifstream in(fname);
    EXPECT_TRUE(in.is_open());
    in.close();
    remove(fname.c_str());

    ControlLoopRunner::release(data);
    delete plant;
}
