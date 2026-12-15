#include <gtest/gtest.h>

#include <array>
#include <cmath>
#include <string>

#include "Model1_6.h"
#include "Model2_8.h"
#include "Model3_10.h"
#include "PIDController.h"
#include "StabilityAnalyzer.h"

TEST(PidRegulator, MathClampAndClear)
{
    {
        SCOPED_TRACE("такт 0: память пуста, приращение = Kp*e + Ki*e*dt");
        PidRegulator pid(2.0, 0.5, 0.2, 1.0, -10.0, 10.0);

        EXPECT_DOUBLE_EQ(pid.compute(1.0, 0.0), 2.7);
    }
    {
        SCOPED_TRACE("такт 1: подхватывается история ошибок e(t-1), e(t-2)");
        PidRegulator pid(2.0, 0.5, 0.2, 1.0, -10.0, 10.0);
        pid.compute(1.0, 0.0);
        EXPECT_NEAR(pid.compute(1.0, 0.5), 2.7 - 1.05, 1e-12);
    }
    {
        SCOPED_TRACE("ограничение диапазоном актуатора и удержание на границе");
        PidRegulator pid(100.0, 0.0, 0.0, 1.0, -5.0, 5.0);
        EXPECT_DOUBLE_EQ(pid.compute(50.0, 0.0), 5.0);
        EXPECT_DOUBLE_EQ(pid.compute(50.0, 0.0), 5.0);
    }
    {
        SCOPED_TRACE("clear() стирает всю накопленную память регулятора");
        PidRegulator pid(2.0, 0.5, 0.2, 1.0, -10.0, 10.0);
        pid.compute(1.0, 0.0);
        pid.clear();
        EXPECT_DOUBLE_EQ(pid.compute(1.0, 0.0), 2.7);
    }
}

TEST(ClosedLoop, FollowsModel16ReferenceTrajectory)
{
    PidRegulator pid(0.2, 0.1, 0.0, 1.0, -100.0, 100.0);
    LinearPlant16 plant(0.4, 0.3, 0.1, 1.0);

    const std::array<double, 4> expectedU = {3.0, 3.1, 3.41, 3.461};
    const std::array<double, 4> expectedY = {3.0, 4.3, 6.03, 7.463};

    double y = 0.0;
    double yPrev = 0.0;
    double yPrev2 = 0.0;
    for (int t = 0; t < 4; ++t)
    {
        SCOPED_TRACE("такт " + std::to_string(t));
        const double u = pid.compute(10.0, y);
        EXPECT_NEAR(u, expectedU[t], 1e-9);
        const double nextY = plant.advance(y, yPrev, yPrev2, u, 1.0);
        yPrev2 = yPrev;
        yPrev = y;
        y = nextY;
        EXPECT_NEAR(y, expectedY[t], 1e-9);
    }
}

TEST(ClosedLoop, ReachesSetpointWithinEps)
{
    PidRegulator pid(0.3, 0.1, 0.0, 1.0, -100.0, 100.0);
    LinearPlant16 plant(0.4, 0.3, 0.1, 1.0);

    const double w = 10.0;
    double y = 0.0;
    double yPrev = 0.0;
    double yPrev2 = 0.0;
    for (int t = 0; t < 200; ++t)
    {
        const double u = pid.compute(w, y);
        const double nextY = plant.advance(y, yPrev, yPrev2, u, 1.0);
        yPrev2 = yPrev;
        yPrev = y;
        y = nextY;
    }
    EXPECT_NEAR(w - y, 0.0, 0.05);
}

TEST(Plants, ReturnKnownValues)
{
    {
        SCOPED_TRACE("вариант 1.6: y(t+1) = a1*y + a2*yPrev + a3*yPrev2 + b*u");
        LinearPlant16 m(0.5, 0.3, 0.2, 2.0);

        EXPECT_DOUBLE_EQ(m.advance(1.0, 2.0, 3.0, 1.0, 1.0), 3.7);
        EXPECT_STREQ(m.title(), "Linear recurrence object of the third order (variant 1.6)");
    }
    {
        SCOPED_TRACE("вариант 2.8: логистическая карта плюс sin-возмущение");
        LogisticPlant28 m(1.0, 2.0, 3.0);

        EXPECT_NEAR(m.advance(0.5, 1.0, 0.0, 1.0, 1.0),
                    2.25 + 3.0 * std::sin(1.0), 1e-12);
    }
    {
        SCOPED_TRACE("вариант 3.10: шаг Эйлера для dy/dt = -a*y + b + u");
        EulerPlant310 m(2.0, 1.0);

        EXPECT_DOUBLE_EQ(m.advance(1.0, 0.0, 0.0, 3.0, 0.5), 2.0);
    }
}

TEST(Stability, LinearModelVerdictsAndReport)
{
    {
        SCOPED_TRACE("устойчивый набор коэффициентов");
        const StabilityReport report = StabilityAnalyzer::analyzeModel1_6(0.4, 0.3, 0.1);
        EXPECT_EQ(report.verdict, StabilityVerdict::Stable);
        EXPECT_LT(report.spectralRadius, 1.0);
        EXPECT_FALSE(StabilityAnalyzer::needsWarning(report));
        EXPECT_TRUE(StabilityAnalyzer::describe(report).find("STABLE") != std::string::npos);
    }
    {
        SCOPED_TRACE("неустойчивый набор: корень z = 2");
        const StabilityReport report = StabilityAnalyzer::analyzeModel1_6(2.0, 0.0, 0.0);
        EXPECT_EQ(report.verdict, StabilityVerdict::Unstable);
        EXPECT_GT(report.spectralRadius, 1.0);
        EXPECT_TRUE(StabilityAnalyzer::needsWarning(report));
        EXPECT_FALSE(StabilityAnalyzer::warningText(report).empty());
    }
    {
        SCOPED_TRACE("стабильность тривиальных полиномов");
        EXPECT_TRUE(StabilityAnalyzer::isStable({1.0}));
        EXPECT_TRUE(StabilityAnalyzer::isStable({1.0, 2.0, 0.0}));
    }
}
