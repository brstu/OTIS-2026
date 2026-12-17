
#include <gtest/gtest.h>
#include "../src/PIDController.h"

#include <stdexcept>

// Проверка пропорциональной составляющей
TEST(PIDControllerTests, ProportionalCalculation)
{
    PIDController pid(2.0, 0.0, 0.0, -100.0, 100.0);

    double output = pid.calculate(10.0, 0.0, 1.0);

    EXPECT_DOUBLE_EQ(output, 20.0);
}

// Проверка интегральной составляющей
TEST(PIDControllerTests, IntegralCalculation)
{
    PIDController pid(0.0, 1.0, 0.0);

    double output = pid.calculate(4.0, 0.0, 0.5);

    EXPECT_DOUBLE_EQ(output, 2.0);
}

// Проверка дифференциальной составляющей
TEST(PIDControllerTests, DerivativeCalculation)
{
    PIDController pid(0.0, 0.0, 1.0);

    pid.calculate(4.0, 0.0, 2.0);

    double output = pid.calculate(4.0, 1.0, 2.0);

    EXPECT_DOUBLE_EQ(output, -0.5);
}

// Проверка ограничения управляющего воздействия
TEST(PIDControllerTests, OutputLimits)
{
    PIDController pid(100.0, 0.0, 0.0, -10.0, 10.0);

    double output = pid.calculate(100.0, 0.0, 1.0);

    EXPECT_DOUBLE_EQ(output, 10.0);
}

// Проверка сброса состояния регулятора
TEST(PIDControllerTests, Reset)
{
    PIDController pid(0.0, 1.0, 0.0);

    pid.calculate(5.0, 0.0, 1.0);

    EXPECT_DOUBLE_EQ(pid.getIntegral(), 5.0);

    pid.reset();

    EXPECT_DOUBLE_EQ(pid.getIntegral(), 0.0);
}

// Проверка обработки неправильного шага времени
TEST(PIDControllerTests, InvalidTimeStep)
{
    PIDController pid(1.0, 1.0, 1.0);

    EXPECT_THROW(
        pid.calculate(10.0, 0.0, 0.0),
        std::invalid_argument
    );
}
