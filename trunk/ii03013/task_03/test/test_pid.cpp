/**
 * @file test_pid.cpp
 * @brief Модульные тесты дискретного ПИД-регулятора.
 */
#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <stdexcept>
#include <vector>

#include "PidController.h"

namespace {

PidParams makeParams(double kp, double ki, double kd, double dt = 0.1) {
    PidParams p;
    p.kp = kp;
    p.ki = ki;
    p.kd = kd;
    p.dt = dt;
    return p;
}

std::vector<double> run(PidController& pid, const std::vector<double>& errors) {
    std::vector<double> outputs;
    for (double e : errors) {
        outputs.push_back(pid.update(e));
    }
    return outputs;
}

}  // namespace

// ============================================================================
// Коэффициенты разностного уравнения
// ============================================================================

TEST(PidCoefficients, MatchDiscreteFormulas) {
    // q0 = Kp + Ki*dt + Kd/dt = 2 + 0.3 + 5 = 7.3
    // q1 = -Kp - 2*Kd/dt      = -2 - 10     = -12
    // q2 = Kd/dt              = 5
    const PidController pid(makeParams(2.0, 3.0, 0.5, 0.1));

    EXPECT_NEAR(pid.q0(), 7.3, 1e-9);
    EXPECT_NEAR(pid.q1(), -12.0, 1e-9);
    EXPECT_NEAR(pid.q2(), 5.0, 1e-9);
}

TEST(PidCoefficients, ProportionalOnlyHasNoHistoryTerms) {
    const PidController pid(makeParams(4.0, 0.0, 0.0));

    EXPECT_DOUBLE_EQ(pid.q0(), 4.0);
    EXPECT_DOUBLE_EQ(pid.q1(), -4.0);
    EXPECT_DOUBLE_EQ(pid.q2(), 0.0);
}

TEST(PidCoefficients, CoefficientsSumToIntegralGainTimesDt) {
    // q0 + q1 + q2 = Ki*dt при любых Kp и Kd
    const PidController pid(makeParams(3.7, 2.0, 0.9, 0.05));

    EXPECT_NEAR(pid.q0() + pid.q1() + pid.q2(), 2.0 * 0.05, 1e-12);
}

TEST(PidAccessors, ReturnConstructionParameters) {
    const PidController pid(makeParams(1.5, 2.5, 0.5, 0.2));

    EXPECT_DOUBLE_EQ(pid.params().kp, 1.5);
    EXPECT_DOUBLE_EQ(pid.params().ki, 2.5);
    EXPECT_DOUBLE_EQ(pid.params().kd, 0.5);
    EXPECT_DOUBLE_EQ(pid.params().dt, 0.2);
}

// ============================================================================
// Ручной расчёт
// ============================================================================

TEST(PidHandCalculation, ProportionalOnly) {
    // u = Kp*e: ошибки 1, 2, 0.5 при Kp = 2 дают 2, 4, 1
    PidController pid(makeParams(2.0, 0.0, 0.0));
    const std::vector<double> u = run(pid, {1.0, 2.0, 0.5});

    ASSERT_EQ(u.size(), 3u);
    EXPECT_NEAR(u[0], 2.0, 1e-12);
    EXPECT_NEAR(u[1], 4.0, 1e-12);
    EXPECT_NEAR(u[2], 1.0, 1e-12);
}

TEST(PidHandCalculation, ProportionalIntegral) {
    // Kp = 1, Ki = 2, dt = 0.1: q0 = 1.2, q1 = -1, q2 = 0.
    // При постоянной ошибке 1 выход растёт на Ki*e*dt = 0.2 за шаг.
    PidController pid(makeParams(1.0, 2.0, 0.0));
    const std::vector<double> u = run(pid, {1.0, 1.0, 1.0});

    ASSERT_EQ(u.size(), 3u);
    EXPECT_NEAR(u[0], 1.2, 1e-12);
    EXPECT_NEAR(u[1], 1.4, 1e-12);
    EXPECT_NEAR(u[2], 1.6, 1e-12);
}

TEST(PidHandCalculation, FullPidShowsDerivativeKick) {
    // Kp = 1, Kd = 0.5, dt = 0.1: q0 = 6, q1 = -11, q2 = 5, ошибки 1, 0, 0.
    //   u0 = 6*1                  = 6   (скачок производной)
    //   u1 = 6 + 6*0 - 11*1       = -5
    //   u2 = -5 + 6*0 - 11*0 + 5*1 = 0
    PidController pid(makeParams(1.0, 0.0, 0.5));
    const std::vector<double> u = run(pid, {1.0, 0.0, 0.0});

    ASSERT_EQ(u.size(), 3u);
    EXPECT_NEAR(u[0], 6.0, 1e-9);
    EXPECT_NEAR(u[1], -5.0, 1e-9);
    EXPECT_NEAR(u[2], 0.0, 1e-9);
}

TEST(PidHandCalculation, LastOutputTracksUpdates) {
    PidController pid(makeParams(2.0, 0.0, 0.0));

    EXPECT_DOUBLE_EQ(pid.lastOutput(), 0.0);
    pid.update(3.0);
    EXPECT_NEAR(pid.lastOutput(), 6.0, 1e-12);
}

// ============================================================================
// Ограничение выхода и защита от насыщения (anti-windup)
// ============================================================================

TEST(PidLimits, OutputIsClampedToRange) {
    PidParams p = makeParams(1.0, 0.0, 0.0);
    p.uMin = -1.0;
    p.uMax = 1.0;
    PidController pid(p);

    const std::vector<double> u = run(pid, {5.0, 5.0, 0.0, -5.0});

    ASSERT_EQ(u.size(), 4u);
    EXPECT_DOUBLE_EQ(u[0], 1.0);    // 5 > uMax
    EXPECT_DOUBLE_EQ(u[1], 1.0);    // остаётся на пределе
    EXPECT_DOUBLE_EQ(u[2], -1.0);   // 1 + q1*5 = -4 -> uMin
    EXPECT_DOUBLE_EQ(u[3], -1.0);
}

TEST(PidLimits, IntegratorDoesNotWindUpWhileSaturated) {
    // Ki = 10, dt = 0.1: q0 = 1, q1 = 0, выход растёт на e за шаг.
    PidParams p = makeParams(0.0, 10.0, 0.0);
    p.uMin = -2.0;
    p.uMax = 2.0;
    PidController pid(p);

    for (int i = 0; i < 100; ++i) {
        pid.update(1.0);   // долго держим ошибку: выход упирается в uMax
    }
    EXPECT_DOUBLE_EQ(pid.lastOutput(), 2.0);

    // Ошибка сменила знак: выход сразу уходит вниз, "хвоста" накопленного интеграла нет.
    EXPECT_DOUBLE_EQ(pid.update(-1.0), 1.0);
}

TEST(PidLimits, InitialOutputRespectsLimits) {
    PidParams p = makeParams(1.0, 0.0, 0.0);
    p.uMin = 5.0;
    p.uMax = 10.0;
    const PidController pid(p);

    EXPECT_DOUBLE_EQ(pid.lastOutput(), 5.0);
}

// ============================================================================
// Состояние покоя, сброс, проверка аргументов
// ============================================================================

TEST(PidInvariants, ZeroErrorKeepsZeroOutput) {
    PidController pid(makeParams(3.0, 2.0, 0.7));
    const std::vector<double> u = run(pid, std::vector<double>(20, 0.0));

    for (double value : u) {
        EXPECT_DOUBLE_EQ(value, 0.0);
    }
}

TEST(PidReset, RestoresInitialState) {
    PidController pid(makeParams(1.0, 2.0, 0.3));
    const std::vector<double> errors = {1.0, 0.5, -0.2, 0.7};

    const std::vector<double> first = run(pid, errors);
    pid.reset();
    const std::vector<double> second = run(pid, errors);

    EXPECT_EQ(first, second);
}

TEST(PidValidation, RejectsNonPositiveOrNonFiniteStep) {
    EXPECT_THROW(PidController(makeParams(1.0, 0.0, 0.0, 0.0)), std::invalid_argument);
    EXPECT_THROW(PidController(makeParams(1.0, 0.0, 0.0, -0.1)), std::invalid_argument);
    EXPECT_THROW(PidController(makeParams(1.0, 0.0, 0.0, std::numeric_limits<double>::quiet_NaN())),
                 std::invalid_argument);
}

TEST(PidValidation, RejectsNonFiniteGains) {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();

    EXPECT_THROW(PidController(makeParams(nan, 0.0, 0.0)), std::invalid_argument);
    EXPECT_THROW(PidController(makeParams(1.0, inf, 0.0)), std::invalid_argument);
    EXPECT_THROW(PidController(makeParams(1.0, 0.0, -inf)), std::invalid_argument);
}

TEST(PidValidation, RejectsInvertedLimits) {
    PidParams p = makeParams(1.0, 0.0, 0.0);
    p.uMin = 2.0;
    p.uMax = 1.0;

    EXPECT_THROW(PidController{p}, std::invalid_argument);
}

TEST(PidValidation, RejectsNonFiniteError) {
    PidController pid(makeParams(1.0, 0.0, 0.0));

    EXPECT_THROW(pid.update(std::numeric_limits<double>::quiet_NaN()), std::invalid_argument);
    EXPECT_THROW(pid.update(std::numeric_limits<double>::infinity()), std::invalid_argument);
}

// ============================================================================
// Перевод классических параметров K, T, Td
// ============================================================================

TEST(PidFromClassical, ConvertsToParallelForm) {
    const PidParams p = PidController::fromClassical(2.0, 0.5, 0.1, 0.1);

    EXPECT_DOUBLE_EQ(p.kp, 2.0);
    EXPECT_DOUBLE_EQ(p.ki, 4.0);     // K/T
    EXPECT_NEAR(p.kd, 0.2, 1e-12);   // K*Td
    EXPECT_DOUBLE_EQ(p.dt, 0.1);
}

TEST(PidFromClassical, InfiniteIntegralTimeDisablesIntegralPart) {
    const PidParams p = PidController::fromClassical(2.0, std::numeric_limits<double>::infinity(), 0.0, 0.1);

    EXPECT_DOUBLE_EQ(p.ki, 0.0);
    EXPECT_DOUBLE_EQ(p.kd, 0.0);
}

TEST(PidFromClassical, RejectsInvalidTimeConstants) {
    EXPECT_THROW(PidController::fromClassical(1.0, 0.0, 0.0, 0.1), std::invalid_argument);
    EXPECT_THROW(PidController::fromClassical(1.0, -1.0, 0.0, 0.1), std::invalid_argument);
    EXPECT_THROW(PidController::fromClassical(1.0, 1.0, -0.1, 0.1), std::invalid_argument);
}

// ============================================================================
// Параметризованные тесты (TEST_P): П-регулятор в инкрементной форме
// даёт u(k) = Kp*e(k) при любых Kp и последовательностях ошибки
// ============================================================================

struct ProportionalCase {
    double kp;
    std::vector<double> errors;
};

class ProportionalEquivalenceTest : public ::testing::TestWithParam<ProportionalCase> {};

TEST_P(ProportionalEquivalenceTest, IncrementalFormEqualsPositionForm) {
    const ProportionalCase& c = GetParam();
    PidController pid(makeParams(c.kp, 0.0, 0.0));

    for (double e : c.errors) {
        EXPECT_NEAR(pid.update(e), c.kp * e, 1e-9) << "Kp = " << c.kp << ", e = " << e;
    }
}

INSTANTIATE_TEST_SUITE_P(
    GainsAndErrors,
    ProportionalEquivalenceTest,
    ::testing::Values(
        ProportionalCase{0.5, {1.0, 2.0, 3.0}},
        ProportionalCase{1.0, {-1.0, 4.0, 0.0, 2.5}},
        ProportionalCase{2.0, {10.0, 8.0, 6.0, 4.0, 2.0}},
        ProportionalCase{5.0, {0.1, -0.1, 0.1, -0.1}},
        ProportionalCase{12.5, {0.0, 0.0, 1.0, 0.0}}
    )
);
