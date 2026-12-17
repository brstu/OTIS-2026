#include <cmath>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>

#include <gtest/gtest.h>

#include "ClosedLoopSimulator.h"
#include "PidRegulator.h"
#include "PlantModels.h"

namespace {

// =========================================================================
// 1. PidRegulator Tests
// =========================================================================

TEST(PidRegulatorTest, ProportionalOnlyMatchesExactGain) {
    PidRegulator pid(2.5, 0.0, 0.0, 1.0, -100.0, 100.0);
    EXPECT_NEAR(pid.compute(4.0), 10.0, 1e-12);
    EXPECT_NEAR(pid.compute(2.0), 5.0, 1e-12);
    EXPECT_NEAR(pid.compute(-3.0), -7.5, 1e-12);
}

TEST(PidRegulatorTest, IncrementalFormulaMatchesHandCalculation) {
    // Kp=2.0, Ki=0.5, Kd=1.0, dt=0.5
    // Step 0: e0=10, e(-1)=0, e(-2)=0
    //   du0 = 2*(10-0) + 0.5*10*0.5 + (1/0.5)*(10-0+0) = 20 + 2.5 + 20 = 42.5 -> u0=42.5
    // Step 1: e1=6, e0=10, e(-1)=0
    //   du1 = 2*(6-10) + 0.5*6*0.5 + 2*(6-20+0) = -8 + 1.5 - 28 = -34.5 -> u1=8.0
    PidRegulator pid(2.0, 0.5, 1.0, 0.5, -200.0, 200.0);
    EXPECT_NEAR(pid.compute(10.0), 42.5, 1e-12);
    EXPECT_NEAR(pid.compute(6.0), 8.0, 1e-12);
    EXPECT_NEAR(pid.lastOutput(), 8.0, 1e-12);
}

TEST(PidRegulatorTest, DiscreteGainsMatchRecurrenceOutput) {
    PidRegulator pid(1.5, 0.4, 0.2, 0.5, -500.0, 500.0);
    const DiscretePidGains g = pid.discreteGains();

    const double e0 = 5.0;
    const double e1 = 3.0;
    const double e2 = 1.0;

    const double u0 = pid.compute(e0);
    const double u1 = pid.compute(e1);
    const double u2 = pid.compute(e2);

    const double expectedU0 = g.q0 * e0;
    const double expectedU1 = expectedU0 + g.q0 * e1 + g.q1 * e0;
    const double expectedU2 = expectedU1 + g.q0 * e2 + g.q1 * e1 + g.q2 * e0;

    EXPECT_NEAR(u0, expectedU0, 1e-12);
    EXPECT_NEAR(u1, expectedU1, 1e-12);
    EXPECT_NEAR(u2, expectedU2, 1e-12);
}

TEST(PidRegulatorTest, ActuatorLimitsPreventWindup) {
    PidRegulator pid(1.0, 5.0, 0.0, 1.0, -10.0, 10.0);

    // Push into upper saturation repeatedly
    for (int i = 0; i < 10; ++i) {
        EXPECT_NEAR(pid.compute(5.0), 10.0, 1e-12);
    }

    // Immediate negative error must immediately lower u below upper limit (no windup lag)
    const double afterReversal = pid.compute(-2.0);
    EXPECT_LT(afterReversal, 10.0);
    EXPECT_GE(afterReversal, -10.0);
}

TEST(PidRegulatorTest, ResetClearsInternalState) {
    PidRegulator pid(1.0, 0.5, 0.2, 1.0, -100.0, 100.0);
    const double first = pid.compute(4.0);
    (void)pid.compute(1.0);

    pid.reset();
    EXPECT_NEAR(pid.lastOutput(), 0.0, 1e-12);
    EXPECT_NEAR(pid.compute(4.0), first, 1e-12);
}

TEST(PidRegulatorTest, RejectsInvalidParameters) {
    const double nanVal = std::numeric_limits<double>::quiet_NaN();
    EXPECT_THROW(PidRegulator(nanVal, 0.1, 0.1), std::invalid_argument);
    EXPECT_THROW(PidRegulator(1.0, 0.1, 0.1, 0.0), std::invalid_argument);
    EXPECT_THROW(PidRegulator(1.0, 0.1, 0.1, -0.5), std::invalid_argument);
    EXPECT_THROW(PidRegulator(1.0, 0.1, 0.1, 1.0, 10.0, 10.0), std::invalid_argument);
    EXPECT_THROW(PidRegulator(1.0, 0.1, 0.1, 1.0, 20.0, -20.0), std::invalid_argument);

    PidRegulator valid(1.0, 0.1, 0.1);
    EXPECT_THROW((void)valid.compute(nanVal), std::invalid_argument);
}

// =========================================================================
// 2. Plant Models Tests (Variant 8: 1.8, 2.10, 3.2)
// =========================================================================

TEST(PlantModelsTest, AutoregressivePlantMatchesEquationAndResets) {
    AutoregressivePlant plant(0.5, 0.2, 0.4, 0.1, 0.0);
    EXPECT_EQ(plant.name(), "Model 1.8 (Linear Autoregressive)");
    EXPECT_NEAR(plant.step(1.0), 0.4, 1e-12);
    EXPECT_NEAR(plant.step(1.0), 0.7, 1e-12);
    EXPECT_NEAR(plant.currentOutput(), 0.7, 1e-12);

    plant.reset();
    EXPECT_NEAR(plant.currentOutput(), 0.0, 1e-12);
    EXPECT_NEAR(plant.step(1.0), 0.4, 1e-12);
}

TEST(PlantModelsTest, TanhCubicPlantMatchesEquationAndResets) {
    TanhCubicPlant plant(0.6, 0.4, 0.0);
    EXPECT_NEAR(plant.step(2.0), 3.2, 1e-12);
    EXPECT_NEAR(plant.step(0.0), 0.6 * std::tanh(3.2), 1e-12);

    plant.reset();
    EXPECT_NEAR(plant.currentOutput(), 0.0, 1e-12);
}

TEST(PlantModelsTest, IntegratorPlantMatchesEulerAndRejectsBadDt) {
    IntegratorPlant plant(0.5, 0.1, 2.0);
    EXPECT_NEAR(plant.step(4.0), 2.2, 1e-12);
    EXPECT_NEAR(plant.step(4.0), 2.4, 1e-12);

    plant.reset();
    EXPECT_NEAR(plant.currentOutput(), 2.0, 1e-12);

    EXPECT_THROW(IntegratorPlant(0.5, 0.0, 0.0), std::invalid_argument);
    EXPECT_THROW(IntegratorPlant(0.5, -0.1, 0.0), std::invalid_argument);
}

// =========================================================================
// 3. ClosedLoopSimulator Tests (Mode A & Mode B)
// =========================================================================

TEST(ClosedLoopSimulatorTest, ModeARunsExactStepCountAndTracksSetpoint) {
    AutoregressivePlant plant(0.5, 0.2, 0.4, 0.1, 0.0);
    PidRegulator pid(0.6, 0.35, 0.1, 1.0, -100.0, 100.0);

    const auto result = ClosedLoopSimulator::runFixedSteps(plant, pid, 25.0, 40);
    ASSERT_EQ(result.history.size(), 40U);
    EXPECT_NEAR(result.history.back().outputAfter, 25.0, 0.05);
}

TEST(ClosedLoopSimulatorTest, ModeBConvergesOnLinearModel) {
    AutoregressivePlant plant(0.5, 0.2, 0.4, 0.1, 0.0);
    PidRegulator pid(0.6, 0.35, 0.1, 1.0, -100.0, 100.0);

    const auto result = ClosedLoopSimulator::runUntilSettled(plant, pid, 20.0, 0.05, 500, 3);
    EXPECT_TRUE(result.converged);
    EXPECT_LT(result.history.size(), 500U);
    EXPECT_LE(std::abs(20.0 - result.history.back().outputAfter), 0.05);
}

TEST(ClosedLoopSimulatorTest, ModeBConvergesOnNonLinearModel) {
    TanhCubicPlant plant(0.6, 0.4, 0.0);
    PidRegulator pid(0.05, 0.05, 0.01, 1.0, -5.0, 5.0);

    const auto result = ClosedLoopSimulator::runUntilSettled(plant, pid, 10.0, 0.05, 500, 3);
    EXPECT_TRUE(result.converged);
    EXPECT_LE(std::abs(10.0 - result.history.back().outputAfter), 0.05);
}

TEST(ClosedLoopSimulatorTest, ModeBConvergesOnDifferentialModel) {
    IntegratorPlant plant(0.5, 0.1, 0.0);
    PidRegulator pid(5.0, 0.5, 0.05, 0.1, -50.0, 50.0);

    const auto result = ClosedLoopSimulator::runUntilSettled(plant, pid, 15.0, 0.05, 500, 3);
    EXPECT_TRUE(result.converged);
    EXPECT_LE(std::abs(15.0 - result.history.back().outputAfter), 0.05);
}

TEST(ClosedLoopSimulatorTest, ModeBStopsAtSafetyLimitWhenUncontrolled) {
    AutoregressivePlant plant(0.5, 0.2, 0.4, 0.1, 0.0);
    PidRegulator zeroPid(0.0, 0.0, 0.0, 1.0, -100.0, 100.0);

    const auto result = ClosedLoopSimulator::runUntilSettled(plant, zeroPid, 20.0, 0.01, 25, 3);
    EXPECT_FALSE(result.converged);
    EXPECT_EQ(result.history.size(), 25U);
}

TEST(ClosedLoopSimulatorTest, ModeBHandlesAlreadySettledInitialState) {
    AutoregressivePlant plant(0.5, 0.2, 0.4, 0.1, 0.0);
    PidRegulator pid(0.6, 0.35, 0.1, 1.0, -100.0, 100.0);

    const auto result = ClosedLoopSimulator::runUntilSettled(plant, pid, 0.0, 0.01, 100, 3);
    EXPECT_TRUE(result.converged);
    EXPECT_EQ(result.history.size(), 3U);
}

TEST(ClosedLoopSimulatorTest, PrintsStructuredTableToStream) {
    AutoregressivePlant plant(0.5, 0.2, 0.4, 0.1, 0.0);
    PidRegulator pid(0.6, 0.35, 0.1);
    const auto result = ClosedLoopSimulator::runFixedSteps(plant, pid, 10.0, 3);

    std::ostringstream oss;
    ClosedLoopSimulator::printTable(oss, plant.kind(), result);
    const std::string output = oss.str();

    EXPECT_NE(output.find("Model 1.8"), std::string::npos);
    EXPECT_NE(output.find("|  Step |"), std::string::npos);
}

TEST(ClosedLoopSimulatorTest, RejectsInvalidSimulationArguments) {
    AutoregressivePlant plant(0.5, 0.2, 0.4, 0.1, 0.0);
    PidRegulator pid(0.6, 0.35, 0.1);
    const double nanVal = std::numeric_limits<double>::quiet_NaN();

    EXPECT_THROW((void)ClosedLoopSimulator::runFixedSteps(plant, pid, 10.0, 0), std::invalid_argument);
    EXPECT_THROW((void)ClosedLoopSimulator::runFixedSteps(plant, pid, nanVal, 10), std::invalid_argument);
    EXPECT_THROW((void)ClosedLoopSimulator::runUntilSettled(plant, pid, 10.0, 0.0), std::invalid_argument);
    EXPECT_THROW((void)ClosedLoopSimulator::runUntilSettled(plant, pid, 10.0, -0.1), std::invalid_argument);
    EXPECT_THROW((void)ClosedLoopSimulator::runUntilSettled(plant, pid, 10.0, 0.01, 0, 3), std::invalid_argument);
    EXPECT_THROW((void)ClosedLoopSimulator::runUntilSettled(plant, pid, 10.0, 0.01, 100, 0), std::invalid_argument);
}

} // namespace