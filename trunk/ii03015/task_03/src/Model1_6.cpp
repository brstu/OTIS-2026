#include "Model1_6.h"

/**
 * @file Model1_6.cpp
 * @brief Реализация линейного объекта третьего порядка (вариант 1.6).
 */

LinearPlant16::LinearPlant16(double a1, double a2, double a3, double b)
    : a1(a1), a2(a2), a3(a3), b(b) {}

double LinearPlant16::advance(double value,
                              double prev1,
                              double prev2,
                              double control,
                              double) const
{
    return a1 * value + a2 * prev1 + a3 * prev2 + b * control;
}

const char* LinearPlant16::title() const
{
    return "Linear recurrence object of the third order (variant 1.6)";
}
