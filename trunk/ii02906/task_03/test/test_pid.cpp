#include <gtest/gtest.h>
#include "PIDController.h"

// 1. Проверка пропорциональной части (Kp)
TEST(PIDTest, ProportionalOnly) {
    PIDController pid(2.0, 0.0, 0.0, 1.0, -100, 100);
    EXPECT_DOUBLE_EQ(pid.calculate(10.0, 5.0), 10.0);
}

// 2. Проверка интегральной части (Ki)
TEST(PIDTest, IntegralOnly) {
    PIDController pid(0.0, 1.0, 0.0, 1.0, -100, 100);
    EXPECT_DOUBLE_EQ(pid.calculate(10.0, 0.0), 10.0); // 1-й шаг
    EXPECT_DOUBLE_EQ(pid.calculate(10.0, 0.0), 20.0); // 2-й шаг (интеграл накапливается)
}

// 3. Проверка ограничения выхода (Anti-windup)
TEST(PIDTest, OutputLimits) {
    PIDController pid(100.0, 0.0, 0.0, 1.0, -5.0, 5.0); // Лимит от -5 до 5
    EXPECT_DOUBLE_EQ(pid.calculate(10.0, 0.0), 5.0); // Должен упереться в 5
}

// 4. Проверка сброса состояния (reset)
TEST(PIDTest, Reset) {
    PIDController pid(1.0, 1.0, 1.0, 1.0, -100, 100);
    pid.calculate(10.0, 0.0); // Накапливаем интеграл
    pid.reset();
    EXPECT_DOUBLE_EQ(pid.calculate(0.0, 0.0), 0.0); // После сброса выход 0
}