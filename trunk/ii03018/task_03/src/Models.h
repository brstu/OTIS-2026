#pragma once
/**
 * @file Models.h
 * @brief Математические модели объекта управления.
 */

#include "model_standard.h"

 /**
  * @class Model1_7
  * @brief Линейная модель: y(k) = a*y(k-1) + b1*u(k) + b2*u(k-1) + b3*u(k-2).
  */
class Model1_7 : public model_standard {
private:
    double y = 0.0;
    double uPrev1 = 0.0;
    double uPrev2 = 0.0;
    double a;
    double b1;
    double b2;
    double b3;

public:
    Model1_7(double aVal, double b1Val, double b2Val, double b3Val);
    double nextStep(double u) override;
    void reset() override;

    static bool checkStability(double aCoeff);
    bool isStable() const;
};

/**
 * @class Model2_9
 * @brief Нелинейная модель: y(k) = a*y(k-1) + b * sqrt(|u(k)|) * sign(u(k)).
 */
class Model2_9 : public model_standard {
private:
    double y = 0.0;
    double a;
    double b;

public:
    Model2_9(double aVal, double bVal);
    double nextStep(double u) override;
    void reset() override;
};

/**
 * @class Model3_1
 * @brief Дифференциальная модель: dy/dt = -a*y + b*u.
 */
class Model3_1 : public model_standard {
private:
    double y = 0.0;
    double a;
    double dt;
    double b;

public:
    Model3_1(double aVal, double dtVal, double bVal = 1.0);
    double nextStep(double u) override;
    void reset() override;
};