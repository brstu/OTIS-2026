#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <stdexcept>

#include "PIDController.h"

namespace {

constexpr double kTol = 1e-12;

double nanValue() {
    return std::numeric_limits<double>::quiet_NaN();
}

double infValue() {
    return std::numeric_limits<double>::infinity();
}

}  // namespace

// ---------------------------------------------------------------------------
// Конструктор, геттеры и валидация параметров
// ---------------------------------------------------------------------------

TEST(PIDControllerTest, ConstructorStoresParameters) {
    PIDController controller(2.5, 0.3, 0.1, 0.5, -10.0, 10.0);

    EXPECT_DOUBLE_EQ(controller.kp(), 2.5);
    EXPECT_DOUBLE_EQ(controller.ki(), 0.3);
    EXPECT_DOUBLE_EQ(controller.kd(), 0.1);
    EXPECT_DOUBLE_EQ(controller.dt(), 0.5);
    EXPECT_DOUBLE_EQ(controller.uMin(), -10.0);
    EXPECT_DOUBLE_EQ(controller.uMax(), 10.0);

    EXPECT_DOUBLE_EQ(controller.lastOutput(), 0.0);
    EXPECT_DOUBLE_EQ(controller.lastDelta(), 0.0);
    EXPECT_DOUBLE_EQ(controller.lastError(), 0.0);
    EXPECT_FALSE(controller.saturated());
}

TEST(PIDControllerTest, RejectsInvalidConstructorParameters) {
    EXPECT_THROW(PIDController(nanValue(), 0.0, 0.0, 1.0, -1.0, 1.0),
                 std::invalid_argument);
    EXPECT_THROW(PIDController(1.0, infValue(), 0.0, 1.0, -1.0, 1.0),
                 std::invalid_argument);
    EXPECT_THROW(PIDController(1.0, 0.0, nanValue(), 1.0, -1.0, 1.0),
                 std::invalid_argument);

    EXPECT_THROW(PIDController(1.0, 0.0, 0.0, 0.0, -1.0, 1.0),
                 std::invalid_argument);
    EXPECT_THROW(PIDController(1.0, 0.0, 0.0, -0.5, -1.0, 1.0),
                 std::invalid_argument);
    EXPECT_THROW(PIDController(1.0, 0.0, 0.0, nanValue(), -1.0, 1.0),
                 std::invalid_argument);

    EXPECT_THROW(PIDController(1.0, 0.0, 0.0, 1.0, 5.0, 5.0),
                 std::invalid_argument);
    EXPECT_THROW(PIDController(1.0, 0.0, 0.0, 1.0, 6.0, 5.0),
                 std::invalid_argument);
    EXPECT_THROW(PIDController(1.0, 0.0, 0.0, 1.0, -infValue(), 1.0),
                 std::invalid_argument);
}

TEST(PIDControllerTest, SettersValidateAndUpdateParameters) {
    PIDController controller(1.0, 0.0, 0.0, 1.0, -5.0, 5.0);

    controller.setGains(3.0, 0.2, 0.4);
    EXPECT_DOUBLE_EQ(controller.kp(), 3.0);
    EXPECT_DOUBLE_EQ(controller.ki(), 0.2);
    EXPECT_DOUBLE_EQ(controller.kd(), 0.4);

    controller.setLimits(-20.0, 30.0);
    EXPECT_DOUBLE_EQ(controller.uMin(), -20.0);
    EXPECT_DOUBLE_EQ(controller.uMax(), 30.0);

    controller.setDt(0.25);
    EXPECT_DOUBLE_EQ(controller.dt(), 0.25);

    EXPECT_THROW(controller.setGains(nanValue(), 0.0, 0.0), std::invalid_argument);
    EXPECT_THROW(controller.setGains(0.0, infValue(), 0.0), std::invalid_argument);
    EXPECT_THROW(controller.setGains(0.0, 0.0, nanValue()), std::invalid_argument);
    EXPECT_THROW(controller.setLimits(3.0, 2.0), std::invalid_argument);
    EXPECT_THROW(controller.setLimits(nanValue(), 2.0), std::invalid_argument);
    EXPECT_THROW(controller.setDt(0.0), std::invalid_argument);
    EXPECT_THROW(controller.setDt(-1.0), std::invalid_argument);

    // После неудачных вызовов параметры не изменились.
    EXPECT_DOUBLE_EQ(controller.kp(), 3.0);
    EXPECT_DOUBLE_EQ(controller.dt(), 0.25);
    EXPECT_DOUBLE_EQ(controller.uMin(), -20.0);
    EXPECT_DOUBLE_EQ(controller.uMax(), 30.0);
}

// ---------------------------------------------------------------------------
// Частные случаи закона регулирования
// ---------------------------------------------------------------------------

TEST(PIDControllerTest, ProportionalOnlyKeepsProportionalLaw) {
    PIDController controller(2.0, 0.0, 0.0, 1.0, -100.0, 100.0);

    EXPECT_NEAR(controller.stepError(1.0), 2.0, kTol);
    EXPECT_NEAR(controller.stepError(1.0), 2.0, kTol);
    EXPECT_NEAR(controller.stepError(0.5), 1.0, kTol);
    EXPECT_NEAR(controller.stepError(0.0), 0.0, kTol);
}

TEST(PIDControllerTest, IntegralOnlyAccumulatesScaledError) {
    PIDController controller(0.0, 0.5, 0.0, 2.0, -100.0, 100.0);

    // delta u = Ki * e * dt = 0.5 * 1 * 2 = 1
    EXPECT_NEAR(controller.stepError(1.0), 1.0, kTol);
    EXPECT_NEAR(controller.stepError(1.0), 2.0, kTol);
    EXPECT_NEAR(controller.stepError(-0.5), 1.5, kTol);
}

TEST(PIDControllerTest, DerivativeOnlyRespondsToErrorChange) {
    PIDController controller(0.0, 0.0, 1.0, 1.0, -100.0, 100.0);

    // Ошибка 0 -> 1 (нарастание) -> 2 -> 3 (постоянная скорость).
    EXPECT_NEAR(controller.stepError(1.0), 1.0, kTol);
    EXPECT_NEAR(controller.stepError(2.0), 1.0, kTol);
    EXPECT_NEAR(controller.stepError(3.0), 1.0, kTol);

    // Ошибка постоянна — производная равна нулю.
    EXPECT_NEAR(controller.stepError(3.0), 0.0, kTol);
}

TEST(PIDControllerTest, DiscreteIncrementalFormulaMatchesManualCalculation) {
    const double kp = 1.2;
    const double ki = 0.3;
    const double kd = 0.4;
    const double dt = 0.5;
    PIDController controller(kp, ki, kd, dt, -50.0, 50.0);

    const double errors[] = {1.0, 2.0, 0.5, -1.0, -1.0};
    double e1 = 0.0;
    double e2 = 0.0;
    double u = 0.0;

    for (double e : errors) {
        const double delta =
            kp * (e - e1) + ki * e * dt + (kd / dt) * (e - 2.0 * e1 + e2);
        u += delta;

        const double expectedU = std::max(-50.0, std::min(50.0, u));
        u = expectedU;

        const double actual = controller.stepError(e);
        EXPECT_NEAR(actual, expectedU, kTol);
        EXPECT_NEAR(controller.lastOutput(), expectedU, kTol);
        EXPECT_NEAR(controller.lastDelta(), delta, kTol);
        EXPECT_NEAR(controller.lastError(), e, kTol);

        e2 = e1;
        e1 = e;
    }
}

TEST(PIDControllerTest, QCoefficientsRepresentIncrementalLaw) {
    PIDController controller(1.2, 0.3, 0.4, 0.5, -50.0, 50.0);

    EXPECT_NEAR(controller.q0(), 1.2 + 0.3 * 0.5 + 0.4 / 0.5, kTol);
    EXPECT_NEAR(controller.q1(), -1.2 - 2.0 * 0.4 / 0.5, kTol);
    EXPECT_NEAR(controller.q2(), 0.4 / 0.5, kTol);

    const double e = 1.7;
    const double e1 = 0.9;
    const double e2 = -0.3;

    controller.stepError(e2);
    controller.stepError(e1);
    controller.stepError(e);

    const double deltaByQ =
        controller.q0() * e + controller.q1() * e1 + controller.q2() * e2;
    EXPECT_NEAR(controller.lastDelta(), deltaByQ, kTol);
}

TEST(PIDControllerTest, StepBySetpointMatchesStepByError) {
    PIDController bySetpoint(1.5, 0.2, 0.3, 0.5, -20.0, 20.0);
    PIDController byError(1.5, 0.2, 0.3, 0.5, -20.0, 20.0);

    const double pairs[][2] = {{10.0, 0.0}, {10.0, 4.0}, {8.0, 7.0}};
    for (const auto& pair : pairs) {
        const double w = pair[0];
        const double y = pair[1];
        EXPECT_NEAR(bySetpoint.step(w, y), byError.stepError(w - y), kTol);
    }
}

// ---------------------------------------------------------------------------
// Ограничение управления и anti-windup
// ---------------------------------------------------------------------------

TEST(PIDControllerTest, ControlSignalIsClampedAndFlagged) {
    PIDController controller(10.0, 0.0, 0.0, 1.0, -5.0, 5.0);

    EXPECT_DOUBLE_EQ(controller.stepError(1.0), 5.0);   // 10 -> clamp 5
    EXPECT_TRUE(controller.saturated());

    EXPECT_DOUBLE_EQ(controller.stepError(0.0), -5.0);  // 5 + 10*(0-1) = -5
    EXPECT_FALSE(controller.saturated());

    EXPECT_DOUBLE_EQ(controller.stepError(0.2), -3.0);  // -5 + 10*(0.2-0) = -3
    EXPECT_FALSE(controller.saturated());

    EXPECT_DOUBLE_EQ(controller.stepError(-1.0), -5.0);  // -3 + 10*(-1.2) -> clamp -5
    EXPECT_TRUE(controller.saturated());
}

TEST(PIDControllerTest, AntiWindupPreventsIntegralOverflow) {
    PIDController controller(0.0, 1.0, 0.0, 1.0, -5.0, 5.0);

    // Десять шагов с e = +1: без anti-windup интеграл накопил бы 10.
    for (int i = 0; i < 10; ++i) {
        controller.stepError(1.0);
    }
    EXPECT_NEAR(controller.lastOutput(), 5.0, kTol);
    EXPECT_TRUE(controller.saturated());

    // Пять шагов с e = -1: из-за хранения ограниченного u(k-1) = 5
    // управление возвращается к нулю, а не остаётся на уровне 5.
    for (int i = 0; i < 5; ++i) {
        controller.stepError(-1.0);
    }
    EXPECT_NEAR(controller.lastOutput(), 0.0, kTol);
    EXPECT_FALSE(controller.saturated());
}

TEST(PIDControllerTest, ResetClearsStateAndSaturation) {
    PIDController controller(0.0, 1.0, 0.0, 1.0, -5.0, 5.0);

    for (int i = 0; i < 8; ++i) {
        controller.stepError(2.0);
    }
    EXPECT_NEAR(controller.lastOutput(), 5.0, kTol);
    EXPECT_TRUE(controller.saturated());
    EXPECT_NEAR(controller.lastError(), 2.0, kTol);

    controller.reset();

    EXPECT_DOUBLE_EQ(controller.lastOutput(), 0.0);
    EXPECT_DOUBLE_EQ(controller.lastDelta(), 0.0);
    EXPECT_DOUBLE_EQ(controller.lastError(), 0.0);
    EXPECT_FALSE(controller.saturated());

    // После сброса первый шаг ведёт себя как у нового регулятора.
    EXPECT_NEAR(controller.stepError(1.0), 1.0, kTol);
}
