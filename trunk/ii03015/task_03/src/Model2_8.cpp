#include "Model2_8.h"
#include <cmath>

/**
 * @file Model2_8.cpp
 * @brief Реализация нелинейного объекта: логистическая карта плюс синус-возмущение.
 */

LogisticPlant28::LogisticPlant28(double a, double b, double c)
    : a(a), b(b), c(c) {}

double LogisticPlant28::advance(double value,
                                double prev1,
                                double,
                                double control,
                                double) const
{
    return a * value * (1.0 - value) + b * control
         + c * std::sin(prev1 * control);
}

const char* LogisticPlant28::title() const
{
    return "Chaotic logistic map with sinusoidal perturbation (variant 2.8)";
}
