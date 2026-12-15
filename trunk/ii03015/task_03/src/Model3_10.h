#pragma once
#include "Model.h"

/**
 * @file Model3_10.h
 * @brief Объект, заданный дифференциальным уравнением; шаг методом Эйлера.
 *
 * Дифференциальное уравнение: dvalue/dt = -a*value + b + control.
 * Численное интегрирование явной схемой Эйлера с шагом step.
 */
class EulerPlant310 final : public PlantBase
{
private:
    double a;
    double b;

public:
    EulerPlant310(double a, double b);

    /// @brief Явная схема Эйлера для уравнения первого порядка.
    double advance(double value,
                   double prev1,
                   double prev2,
                   double control,
                   double step) const override;

    const char* title() const override;
};
