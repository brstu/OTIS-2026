#pragma once
#include "Model.h"

/**
 * @file Model2_8.h
 * @brief Нелинейный объект: логистическая карта с синусоидальным возмущением.
 *
 * Разностное уравнение: value(t+1) = a*value(t)*(1 - value(t))
 *                       + b*control(t) + c*sin(value(t-1)*control(t)).
 */
class LogisticPlant28 final : public PlantBase
{
private:
    double a;
    double b;
    double c;

public:
    LogisticPlant28(double a, double b, double c);

    /// @brief Рекуррентная зависимость логистической карты с возмущением.
    double advance(double value,
                   double prev1,
                   double prev2,
                   double control,
                   double step) const override;

    const char* title() const override;
};
