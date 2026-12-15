#pragma once
#include "Model.h"

/**
 * @file Model1_6.h
 * @brief Линейный объект третьего порядка (вариант 1.6 из ЛР1).
 *
 * Разностное уравнение: value(t+1) = a1*value(t) + a2*value(t-1)
 *                       + a3*value(t-2) + b*control(t).
 */
class LinearPlant16 final : public PlantBase
{
private:
    double a1;
    double a2;
    double a3;
    double b;

public:
    LinearPlant16(double a1, double a2, double a3, double b);

    /// @brief Линейная рекуррентная зависимость третьего порядка.
    double advance(double value,
                   double prev1,
                   double prev2,
                   double control,
                   double step) const override;

    const char* title() const override;
};
