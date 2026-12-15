#include "Model3_10.h"

/**
 * @file Model3_10.cpp
 * @brief Реализация объекта, заданного дифференциальным уравнением первого порядка.
 */

EulerPlant310::EulerPlant310(double a, double b)
    : a(a), b(b) {}

double EulerPlant310::advance(double value,
                              double,
                              double,
                              double control,
                              double step) const
{
    return value + step * (-a * value + b + control);
}

const char* EulerPlant310::title() const
{
    return "First-order differential equation, Euler integration (variant 3.10)";
}
