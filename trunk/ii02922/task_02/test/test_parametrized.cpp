#include <gtest/gtest.h>

#include <cmath>
#include <memory>
#include <string>

#include "InputSignal.h"
#include "Model1_1.h"
#include "Model2_5.h"
#include "Model3_9.h"
#include "Models.h"
#include "StabilityAnalyzer.h"

namespace {

// ---------------------------------------------------------------------------
// 1. Параметризованная проверка первого шага модели.
// ---------------------------------------------------------------------------

struct FirstStepCase {
    const char* id;
    double a;
    double b;
    double u;
    double dt;
};

class FirstStepTest : public ::testing::TestWithParam<FirstStepCase> {};

/// Независимый ручной расчёт первого шага для каждой модели.
double analyticFirstStep(const FirstStepCase& c) {
    const std::string id = c.id;
    if (id == model_ids::kModel11) {
        return c.b * c.u;
    }
    if (id == model_ids::kModel25) {
        if (c.u == 0.0) {
            return 0.0;
        }
        return c.b * std::copysign(1.0, c.u) *
               (1.0 - std::exp(-std::fabs(c.u)));
    }
    return c.dt * c.b * std::tanh(c.u);
}

TEST_P(FirstStepTest, MatchesAnalyticFormula) {
    const FirstStepCase& c = GetParam();
    const std::unique_ptr<Model> model = makeModel(c.id, c.a, c.b);
    EXPECT_NEAR(model->step(c.u, c.dt), analyticFirstStep(c), 1e-12);
}

INSTANTIATE_TEST_SUITE_P(
    ModelStepCases, FirstStepTest,
    ::testing::Values(
        FirstStepCase{model_ids::kModel11, 0.8, 1.0, 1.0, 0.1},
        FirstStepCase{model_ids::kModel11, 0.8, 1.0, 0.0, 0.1},
        FirstStepCase{model_ids::kModel11, -0.5, 2.0, -1.0, 0.1},
        FirstStepCase{model_ids::kModel25, 0.85, 1.2, 1.0, 0.1},
        FirstStepCase{model_ids::kModel25, 0.85, 1.2, -2.5, 0.1},
        FirstStepCase{model_ids::kModel25, 0.85, 1.2, 1e-3, 0.1},
        FirstStepCase{model_ids::kModel39, 0.0, 1.0, 1.0, 0.1},
        FirstStepCase{model_ids::kModel39, 0.0, 2.0, 0.5, 0.05},
        FirstStepCase{model_ids::kModel39, 0.0, 1.0, -100.0, 0.1}));

// ---------------------------------------------------------------------------
// 2. Параметризованная проверка ступенчатого отклика линейной модели
//    по аналитической формуле (разные наборы a, b, u, n).
// ---------------------------------------------------------------------------

struct ResponseCase {
    double a;
    double b;
    double u;
    int n;
};

class LinearStepResponseTest
    : public ::testing::TestWithParam<ResponseCase> {};

TEST_P(LinearStepResponseTest, MatchesAnalyticGeometricSeries) {
    const ResponseCase& c = GetParam();
    Model1_1 model(c.a, c.b);
    double y = 0.0;
    for (int k = 0; k < c.n; ++k) {
        y = model.step(c.u, 0.1);
    }
    EXPECT_NEAR(y, model.analyticStepResponse(c.n, c.u), 1e-11);
}

INSTANTIATE_TEST_SUITE_P(
    LinearResponses, LinearStepResponseTest,
    ::testing::Values(
        ResponseCase{0.8, 1.0, 1.0, 0},
        ResponseCase{0.8, 1.0, 1.0, 1},
        ResponseCase{0.8, 1.0, 1.0, 5},
        ResponseCase{0.8, 1.0, 1.0, 30},
        ResponseCase{0.5, 2.0, -1.0, 10},
        ResponseCase{-0.7, 1.0, 1.0, 11},
        ResponseCase{0.0, 3.0, 2.0, 4}));

// ---------------------------------------------------------------------------
// 3. Параметризованная проверка трёх режимов управления
//    (ступенчатый, импульсный, гармонический).
// ---------------------------------------------------------------------------

struct ControlModeCase {
    SignalType type;
    double amplitude;
    double omega;
};

class ControlModeTest : public ::testing::TestWithParam<ControlModeCase> {};

TEST_P(ControlModeTest, GeneratesExpectedSequence) {
    const ControlModeCase& c = GetParam();
    const std::unique_ptr<InputSignal> signal =
        makeSignal(c.type, c.amplitude, c.omega);

    for (int tau = 0; tau <= 6; ++tau) {
        double expected = 0.0;
        switch (c.type) {
            case SignalType::Step:
                expected = c.amplitude;
                break;
            case SignalType::Impulse:
                expected = (tau == 0) ? c.amplitude : 0.0;
                break;
            case SignalType::Harmonic:
                expected = c.amplitude *
                           std::sin(c.omega * static_cast<double>(tau));
                break;
        }
        EXPECT_NEAR(signal->value(tau), expected, 1e-12)
            << "tau = " << tau;
    }
}

INSTANTIATE_TEST_SUITE_P(
    ControlModes, ControlModeTest,
    ::testing::Values(
        ControlModeCase{SignalType::Step, 2.0, 1.0},
        ControlModeCase{SignalType::Impulse, 3.0, 1.0},
        ControlModeCase{SignalType::Harmonic, 1.5, 1.0},
        ControlModeCase{SignalType::Harmonic, 2.0, 1.5707963267948966}));

// ---------------------------------------------------------------------------
// 4. Параметризованная проверка критерия устойчивости по коэффициенту a.
// ---------------------------------------------------------------------------

struct StabilityCase {
    double a;
    bool stable;
};

class StabilityCoefficientTest
    : public ::testing::TestWithParam<StabilityCase> {};

TEST_P(StabilityCoefficientTest, ReportMatchesExpectedVerdict) {
    const StabilityCase& c = GetParam();
    const StabilityReport report = StabilityAnalyzer::analyzeFirstOrder(c.a);
    EXPECT_EQ(report.stable, c.stable);
    EXPECT_EQ(report.hasWarning(), !c.stable);

    const Model1_1 model(c.a, 1.0);
    EXPECT_EQ(model.isStable(), c.stable);
}

INSTANTIATE_TEST_SUITE_P(
    Coefficients, StabilityCoefficientTest,
    ::testing::Values(
        StabilityCase{-1.5, false},
        StabilityCase{-1.0, false},
        StabilityCase{-0.999, true},
        StabilityCase{0.0, true},
        StabilityCase{0.5, true},
        StabilityCase{0.999, true},
        StabilityCase{1.0, false},
        StabilityCase{1.5, false}));

// ---------------------------------------------------------------------------
// 5. Boundary Value Testing: граничные значения нелинейностей.
// ---------------------------------------------------------------------------

class NonlinearBoundaryTest : public ::testing::TestWithParam<double> {};

TEST_P(NonlinearBoundaryTest, DryFrictionIsBoundedAndOdd) {
    const double u = GetParam();
    const double f = Model2_5::friction(u);

    EXPECT_LE(std::fabs(f), 1.0);
    EXPECT_DOUBLE_EQ(f, -Model2_5::friction(-u));
    if (u == 0.0) {
        EXPECT_DOUBLE_EQ(f, 0.0);
    } else {
        EXPECT_GT(f * u, 0.0);  // знак совпадает со знаком входа
    }
}

TEST_P(NonlinearBoundaryTest, TanhRateStaysWithinBounds) {
    const double u = GetParam();
    Model3_9 model(2.0);
    const double y = model.step(u, 0.1);

    EXPECT_LE(std::fabs(y), 0.2);
    if (u > 0.0) {
        EXPECT_GT(y, 0.0);
    } else if (u < 0.0) {
        EXPECT_LT(y, 0.0);
    } else {
        EXPECT_DOUBLE_EQ(y, 0.0);
    }
}

INSTANTIATE_TEST_SUITE_P(
    BoundaryValues, NonlinearBoundaryTest,
    ::testing::Values(-1e6, -10.0, -1.0, -1e-9, 0.0, 1e-9, 1.0, 10.0, 1e6));

}  // namespace
