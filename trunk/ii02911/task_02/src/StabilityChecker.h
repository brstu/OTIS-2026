#pragma once

#include <ostream>

class StabilityChecker
{
public:
    static bool isModel1_9Stable(double a1, double a2, double a3);

    // Проверяет устойчивость и при неустойчивости выводит предупреждение в поток
    static bool checkAndWarn(double a1, double a2, double a3, std::ostream& out);
};