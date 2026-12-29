#include <gtest/gtest.h>
#include <cmath>
#include "../../task_01/src/Input.h"
#include "Model.h"

// ---------- входные сигналы ----------

TEST(Input, StepIsOne)
{
    EXPECT_EQ(1.0, step(0));
    EXPECT_EQ(1.0, step(5));
}

TEST(Input, ImpulseOnlyAtZero)
{
    EXPECT_EQ(1.0, impulse(0));
    EXPECT_EQ(0.0, impulse(0.5));
    EXPECT_EQ(0.0, impulse(3));
}

TEST(Input, HarmonicIsSine)
{
    EXPECT_NEAR(0.0, harmonic(0), 1e-9);
    EXPECT_NEAR(1.0, harmonic(3.14159265358979 / 2), 1e-9);
}

// ---------- значения, посчитанные вручную ----------

TEST(Model11, HandComputed)
{
    Model11 m(0.5, 2.0);
    EXPECT_NEAR(2.5, m.calculate(1, 1), 1e-9);    // 0.5*1 + 2*1
    EXPECT_NEAR(1.0, m.calculate(2, 0), 1e-9);    // 0.5*2
}

TEST(Model25, HandComputed)
{
    Model25 m(0.5, 2.0);
    EXPECT_NEAR(1.2642411, m.calculate(0, 1), 1e-6);    // 2*(1 - e^-1)
    EXPECT_NEAR(-1.2642411, m.calculate(0, -1), 1e-6);
    EXPECT_NEAR(1.7642411, m.calculate(1, 1), 1e-6);    // 0.5 + 1.2642411
}

TEST(Model39, HandComputed)
{
    Model39 m(2.0, 0.1);
    EXPECT_NEAR(0.1523188, m.calculate(0, 1), 1e-6);    // 0.1*2*tanh(1)
    EXPECT_NEAR(1.0, m.calculate(1, 0), 1e-9);
}

// ---------- граничные значения нелинейностей ----------

TEST(Model25, ZeroInput)
{
    Model25 m(0.5, 2.0);
    EXPECT_NEAR(1.5, m.calculate(3, 0), 1e-9);          // остаётся только a*y
}

TEST(Model25, Saturation)
{
    Model25 m(0.5, 2.0);
    EXPECT_NEAR(2.0, m.calculate(0, 50), 1e-9);         // стремится к +b
    EXPECT_NEAR(-2.0, m.calculate(0, -50), 1e-9);       // стремится к -b
}

TEST(Model39, Saturation)
{
    Model39 m(2.0, 0.1);
    EXPECT_NEAR(0.2, m.calculate(0, 20), 1e-9);         // tanh -> 1, шаг = h*b
    EXPECT_NEAR(-0.2, m.calculate(0, -20), 1e-9);
}

// ---------- инвариант: состояние покоя ----------

TEST(Rest, ZeroInputZeroStateStaysZero)
{
    Model11 m1(0.5, 2.0);
    Model25 m2(0.5, 2.0);
    Model39 m3(2.0, 0.1);
    EXPECT_EQ(0.0, m1.calculate(0, 0));
    EXPECT_EQ(0.0, m2.calculate(0, 0));
    EXPECT_EQ(0.0, m3.calculate(0, 0));
}

// ---------- TEST_P: модель 1.1, ступенька ----------
// Для a != 1, y0 = 0, u = 1:  y_n = b*(1 - a^n)/(1 - a)

class Model11Step : public ::testing::TestWithParam<double>
{
};

TEST_P(Model11Step, MatchesFormula)
{
    double a = GetParam();
    double b = 2.0;
    Model11 m(a, b);

    double y = 0;
    for (int n = 1; n <= 10; n++)
    {
        y = m.calculate(y, step(0));
        double expected = b * (1 - std::pow(a, n)) / (1 - a);
        EXPECT_NEAR(expected, y, 1e-9) << "n = " << n;
    }
}

INSTANTIATE_TEST_SUITE_P(Coefficients, Model11Step,
                         ::testing::Values(0.5, -0.5, 0.9, 0.0));

// ---------- TEST_P: сходимость при |a| < 1 ----------

class Model11Convergence : public ::testing::TestWithParam<double>
{
};

TEST_P(Model11Convergence, GoesToFixedPoint)
{
    double a = GetParam();
    double b = 2.0;
    Model11 m(a, b);

    double y = 0;
    for (int n = 0; n < 400; n++)
        y = m.calculate(y, step(0));

    EXPECT_NEAR(b / (1 - a), y, 1e-6);
}

INSTANTIATE_TEST_SUITE_P(StableA, Model11Convergence,
                         ::testing::Values(0.5, -0.5, 0.9));

// ---------- TEST_P: подмена входного сигнала (step / impulse / harmonic) ----------
// При a = 0 модель даёт y(k+1) = b*u(k)

class InputModes : public ::testing::TestWithParam<double (*)(double)>
{
};

TEST_P(InputModes, OutputFollowsInput)
{
    double (*input)(double) = GetParam();
    Model11 m(0.0, 2.0);
    double h = 0.5;

    double y = 0;
    for (int k = 0; k < 10; k++)
    {
        double u = input(k * h);
        y = m.calculate(y, u);
        EXPECT_NEAR(2.0 * u, y, 1e-9) << "k = " << k;
    }
}

INSTANTIATE_TEST_SUITE_P(Signals, InputModes,
                         ::testing::Values(step, impulse, harmonic));

// ---------- метод Эйлера (модель 3.9) против аналитики ----------
// u = 1:  dy/dt = b*tanh(1) = const,  точное решение y(t) = b*tanh(1)*t

class EulerStep : public ::testing::TestWithParam<double>
{
};

TEST_P(EulerStep, MatchesAnalytic)
{
    double h = GetParam();
    double b = 2.0;
    Model39 m(b, h);

    double y = 0;
    int n = 10;
    for (int i = 0; i < n; i++)
        y = m.calculate(y, step(0));

    double exact = b * std::tanh(1.0) * (n * h);
    EXPECT_NEAR(exact, y, 1e-9);
}

INSTANTIATE_TEST_SUITE_P(Steps, EulerStep, ::testing::Values(0.5, 0.1, 0.01));

// ---------- неустойчивая система расходится ----------

TEST(Model11, UnstableDiverges)
{
    Model11 m(2.0, 1.0);          // y_n = 2^n - 1
    double y = 0;
    for (int i = 0; i < 30; i++)
        y = m.calculate(y, step(0));
    EXPECT_GT(y, 1e8);
}