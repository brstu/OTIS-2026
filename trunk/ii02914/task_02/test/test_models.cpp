// Тесты правильности значений, выдаваемых моделями (ручной расчёт).
#include <gtest/gtest.h>

#include <cmath>
#include <memory>
#include <vector>

#include "Model.h"
#include "Model1_9.h"
#include "Model2_3.h"
#include "Model3_7.h"

namespace {
    constexpr double kTol = 1e-12;
}

// ---------------------------------------------------------------- Model 1.9
// y(t+1) = a1*y(t) + a2*y(t-1) + a3*y(t-2) + b1*u(t)

TEST(Model1_9Test, StepResponseMatchesHandCalculation) {
    // a1=0.4, a2=0.3, a3=0.1, b1=0.5, y0=0, u=1
    // y1 = 0.5
    // y2 = 0.4*0.5  + 0.3*0   + 0.1*0   + 0.5 = 0.7
    // y3 = 0.4*0.7  + 0.3*0.5 + 0.1*0   + 0.5 = 0.93
    // y4 = 0.4*0.93 + 0.3*0.7 + 0.1*0.5 + 0.5 = 1.132
    Model1_9 m(0.4, 0.3, 0.1, 0.5, 0.0);
    EXPECT_NEAR(m.step(1.0), 0.5, kTol);
    EXPECT_NEAR(m.step(1.0), 0.7, kTol);
    EXPECT_NEAR(m.step(1.0), 0.93, kTol);
    EXPECT_NEAR(m.step(1.0), 1.132, kTol);
}

TEST(Model1_9Test, HistoryIsShiftedCorrectlyFromNonZeroInitialState) {
    // y0 = 1 (вся история = 1), b1 = 0, u = 0, a = (0.5, 0.25, 0.125)
    // y1 = 0.5*1     + 0.25*1     + 0.125*1 = 0.875
    // y2 = 0.5*0.875 + 0.25*1     + 0.125*1 = 0.8125
    // y3 = 0.5*0.8125+ 0.25*0.875 + 0.125*1 = 0.75
    Model1_9 m(0.5, 0.25, 0.125, 0.0, 1.0);
    EXPECT_NEAR(m.step(0.0), 0.875, kTol);
    EXPECT_NEAR(m.step(0.0), 0.8125, kTol);
    EXPECT_NEAR(m.step(0.0), 0.75, kTol);
}

TEST(Model1_9Test, OnlyInputGainWhenFeedbackCoefficientsAreZero) {
    Model1_9 m(0.0, 0.0, 0.0, 2.0, 0.0);
    EXPECT_NEAR(m.step(3.0), 6.0, kTol); // y = b1*u
    EXPECT_NEAR(m.step(-1.0), -2.0, kTol); // нет памяти
}

TEST(Model1_9Test, ResetRestoresStateAndHistory) {
    Model1_9 m(0.4, 0.3, 0.1, 0.5, 0.0);
    for (int i = 0; i < 5; ++i) {
        m.step(1.0);
    }
    m.reset(0.0);
    // После сброса траектория совпадает с траекторией новой модели
    EXPECT_NEAR(m.step(1.0), 0.5, kTol);
    EXPECT_NEAR(m.step(1.0), 0.7, kTol);
}

TEST(Model1_9Test, ResetToNonZeroValueFillsWholeHistory) {
    Model1_9 m(0.5, 0.25, 0.125, 0.0, 0.0);
    m.step(0.0);
    m.reset(2.0);
    // y = (0.5 + 0.25 + 0.125) * 2 = 1.75
    EXPECT_NEAR(m.step(0.0), 1.75, kTol);
}

// ---------------------------------------------------------------- Model 2.3
// y(k+1) = alpha*y(k) + beta*deadzone(u(k), delta)

TEST(Model2_3Test, StepResponseMatchesHandCalculation) {
    // alpha=0.6, beta=0.4, delta=0.2, u=1  =>  deadzone = 0.8, прирост = 0.32
    // y1 = 0.32;  y2 = 0.6*0.32 + 0.32 = 0.512;  y3 = 0.6*0.512 + 0.32 = 0.6272
    Model2_3 m(0.6, 0.4, 0.2, 0.0);
    EXPECT_NEAR(m.step(1.0), 0.32, kTol);
    EXPECT_NEAR(m.step(1.0), 0.512, kTol);
    EXPECT_NEAR(m.step(1.0), 0.6272, kTol);
}

TEST(Model2_3Test, NegativeBranchOfDeadzone) {
    // u = -1  =>  deadzone = -1 + 0.2 = -0.8  =>  y1 = 0.4*(-0.8) = -0.32
    Model2_3 m(0.6, 0.4, 0.2, 0.0);
    EXPECT_NEAR(m.step(-1.0), -0.32, kTol);
}

TEST(Model2_3Test, InsideDeadzoneOnlyDecays) {
    // |u| = 0.1 < delta  =>  вход не влияет, y(k+1) = alpha*y(k)
    Model2_3 m(0.6, 0.4, 0.2, 1.0);
    EXPECT_NEAR(m.step(0.1), 0.6, kTol);
    EXPECT_NEAR(m.step(-0.1), 0.36, kTol);
}

TEST(Model2_3Test, ImpulseResponseDecaysGeometrically) {
    // u = {1, 0, 0, ...}:  y1 = 0.32, далее умножение на alpha = 0.6
    Model2_3 m(0.6, 0.4, 0.2, 0.0);
    EXPECT_NEAR(m.step(1.0), 0.32, kTol);
    EXPECT_NEAR(m.step(0.0), 0.192, kTol);
    EXPECT_NEAR(m.step(0.0), 0.1152, kTol);
    EXPECT_NEAR(m.step(0.0), 0.06912, kTol);
}

// ---------------------------------------------------------------- Model 3.7
// dy/dt = -exp(a)*y + b*u,  метод Эйлера: y(k+1) = y(k) + dt*(-exp(a)*y(k) + b*u(k))

TEST(Model3_7Test, EulerStepsMatchHandCalculation) {
    // a=0 (exp(a)=1), b=1, dt=0.1, u=1, y0=0
    // y1 = 0 + 0.1*(-0   + 1) = 0.1
    // y2 = 0.1 + 0.1*(-0.1  + 1) = 0.19
    // y3 = 0.19+ 0.1*(-0.19 + 1) = 0.271
    Model3_7 m(0.0, 1.0, 0.1, 0.0);
    EXPECT_NEAR(m.step(1.0), 0.1, kTol);
    EXPECT_NEAR(m.step(1.0), 0.19, kTol);
    EXPECT_NEAR(m.step(1.0), 0.271, kTol);
}

TEST(Model3_7Test, ExponentialCoefficientIsUsed) {
    // a = ln 2  =>  exp(a) = 2;  y0=1, b=0, u=0, dt=0.1  =>  y1 = 1 + 0.1*(-2) = 0.8
    Model3_7 m(std::log(2.0), 0.0, 0.1, 1.0);
    EXPECT_NEAR(m.step(0.0), 0.8, kTol);
}

TEST(Model3_7Test, ResetUsesBaseClassBehaviour) {
    Model3_7 m(0.0, 1.0, 0.1, 0.0);
    m.step(1.0);
    m.step(1.0);
    m.reset(0.0);
    EXPECT_NEAR(m.step(1.0), 0.1, kTol);
}

// ------------------------------------------------------------ Полиморфизм
TEST(ModelPolymorphismTest, StepWorksThroughBasePointer) {
    std::vector<std::unique_ptr<Model>> models;
    models.push_back(std::make_unique<Model1_9>(0.4, 0.3, 0.1, 0.5, 0.0));
    models.push_back(std::make_unique<Model2_3>(0.6, 0.4, 0.2, 0.0));
    models.push_back(std::make_unique<Model3_7>(0.0, 1.0, 0.1, 0.0));

    const double expected_first_step[] = {0.5, 0.32, 0.1};
    for (std::size_t i = 0; i < models.size(); ++i) {
        EXPECT_NEAR(models[i]->step(1.0), expected_first_step[i], kTol) << "model index " << i;
    }
}
