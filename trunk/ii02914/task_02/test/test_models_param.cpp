// Параметризованные тесты (TEST_P): один код теста - много наборов входных данных.
#include <gtest/gtest.h>

#include <cmath>
#include <functional>
#include <memory>
#include <string>

#include "Model.h"
#include "Model1_9.h"
#include "Model2_3.h"
#include "Model3_7.h"

// =====================================================================
// 1. Сходимость к установившемуся значению при ступенчатом входе
// =====================================================================
struct ConvergenceCase {
    std::string label;                          // имя набора (для вывода)
    std::function<std::unique_ptr<Model>()> make;
    double u;                                   // постоянный вход
    double expected_steady_state;               // аналитическое значение y(inf)
    int steps;                                  // сколько шагов моделируем
    double tolerance;
};

class SteadyStateConvergence : public ::testing::TestWithParam<ConvergenceCase> {};

TEST_P(SteadyStateConvergence, StepInputConvergesToAnalyticalValue) {
    const ConvergenceCase& c = GetParam();
    auto model = c.make();

    double y = 0.0;
    for (int k = 0; k < c.steps; ++k) {
        y = model->step(c.u);
    }
    EXPECT_NEAR(y, c.expected_steady_state, c.tolerance) << c.label;
}

INSTANTIATE_TEST_SUITE_P(
    AllModels, SteadyStateConvergence,
    ::testing::Values(
        // Model 1.9: y_inf = b1*u / (1 - a1 - a2 - a3)
        ConvergenceCase{"M19_a04_03_01", [] { return std::make_unique<Model1_9>(0.4, 0.3, 0.1, 0.5); },
                        1.0, 0.5 / (1.0 - 0.8), 200, 1e-6},
        ConvergenceCase{"M19_a01_01_01", [] { return std::make_unique<Model1_9>(0.1, 0.1, 0.1, 1.0); },
                        1.0, 1.0 / 0.7, 100, 1e-9},
        ConvergenceCase{"M19_mixed_sign", [] { return std::make_unique<Model1_9>(-0.3, 0.2, 0.1, 1.0); },
                        1.0, 1.0, 100, 1e-9},
        // Model 2.3: y_inf = beta*deadzone(u) / (1 - alpha)
        ConvergenceCase{"M23_u1_delta02", [] { return std::make_unique<Model2_3>(0.6, 0.4, 0.2); },
                        1.0, 0.4 * 0.8 / 0.4, 100, 1e-9},
        ConvergenceCase{"M23_neg_alpha", [] { return std::make_unique<Model2_3>(-0.5, 1.0, 0.0); },
                        1.0, 1.0 / 1.5, 100, 1e-9},
        ConvergenceCase{"M23_slow_pole", [] { return std::make_unique<Model2_3>(0.9, 0.1, 0.5); },
                        2.0, 0.1 * 1.5 / 0.1, 600, 1e-9},
        // Model 3.7 (Эйлер): y_inf = b*u / exp(a)
        ConvergenceCase{"M37_a05_b08", [] { return std::make_unique<Model3_7>(0.5, 0.8, 0.1); },
                        1.0, 0.8 / std::exp(0.5), 300, 1e-9},
        ConvergenceCase{"M37_a0_dt05", [] { return std::make_unique<Model3_7>(0.0, 1.0, 0.5); },
                        1.0, 1.0, 100, 1e-9},
        ConvergenceCase{"M37_a_minus1", [] { return std::make_unique<Model3_7>(-1.0, 2.0, 0.2); },
                        1.0, 2.0 / std::exp(-1.0), 600, 1e-9}),
    [](const ::testing::TestParamInfo<ConvergenceCase>& info) { return info.param.label; });

// =====================================================================
// 2. Граничные значения зоны нечувствительности (Model 2.3)
//    deadzone(u, delta): 0 при |u| <= delta, u -/+ delta иначе
// =====================================================================
struct DeadzoneCase {
    std::string label;
    double u;
    double expected_y1; // y1 при y0 = 0:  beta * deadzone(u)
};

class DeadzoneBoundary : public ::testing::TestWithParam<DeadzoneCase> {};

TEST_P(DeadzoneBoundary, FirstStepFromRestMatchesDeadzoneDefinition) {
    constexpr double alpha = 0.6;
    constexpr double beta = 0.4;
    constexpr double delta = 0.2;
    Model2_3 m(alpha, beta, delta, 0.0);
    EXPECT_NEAR(m.step(GetParam().u), GetParam().expected_y1, 1e-12) << GetParam().label;
}

INSTANTIATE_TEST_SUITE_P(
    Points, DeadzoneBoundary,
    ::testing::Values(
        DeadzoneCase{"u_equals_plus_delta", 0.2, 0.0},          // граница: ровно 0
        DeadzoneCase{"u_equals_minus_delta", -0.2, 0.0},        // граница: ровно 0
        DeadzoneCase{"just_above_plus_delta", 0.2 + 1e-3, 0.4 * 1e-3},
        DeadzoneCase{"just_below_minus_delta", -0.2 - 1e-3, -0.4 * 1e-3},
        DeadzoneCase{"just_inside_plus", 0.2 - 1e-6, 0.0},
        DeadzoneCase{"zero_input", 0.0, 0.0},
        DeadzoneCase{"large_positive", 1.0, 0.32},
        DeadzoneCase{"large_negative", -1.0, -0.32}),
    [](const ::testing::TestParamInfo<DeadzoneCase>& info) { return info.param.label; });

// =====================================================================
// 3. Шаг Эйлера (Model 3.7) в сравнении с аналитическим решением
//    y' = -lambda*y + b*u,  y(0)=0,  u=const  =>  y(t) = (b*u/lambda)*(1 - exp(-lambda*t))
//    Глобальная погрешность метода Эйлера в момент t=1 имеет порядок O(dt)
// =====================================================================
class EulerVsAnalytic : public ::testing::TestWithParam<double> {};

TEST_P(EulerVsAnalytic, ErrorAtUnitTimeIsFirstOrderInStep) {
    const double dt = GetParam();
    const double a = 0.0;               // lambda = exp(0) = 1
    const double b = 1.0;
    const int steps = static_cast<int>(std::lround(1.0 / dt));

    Model3_7 m(a, b, dt, 0.0);
    double y = 0.0;
    for (int k = 0; k < steps; ++k) {
        y = m.step(1.0);
    }

    const double exact = 1.0 - std::exp(-1.0);
    const double err = std::abs(y - exact);
    EXPECT_LT(err, 0.25 * dt) << "dt = " << dt;   // фактически err ~ 0.19*dt
    EXPECT_GT(err, 0.0);                          // метод приближённый, не точный
}

INSTANTIATE_TEST_SUITE_P(Steps, EulerVsAnalytic, ::testing::Values(0.1, 0.05, 0.01, 0.001));
