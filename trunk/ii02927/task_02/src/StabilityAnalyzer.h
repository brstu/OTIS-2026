#pragma once
#include <cmath>
#include <string>

// Анализ устойчивости линейной дискретной модели 3-го порядка:
// z^3 - a1*z^2 - a2*z - a3 = 0
// Критерий Джури: все корни должны лежать внутри единичного круга |z| < 1.
class StabilityAnalyzer
{
public:
    static bool isStable(double a1, double a2, double a3)
    {
        const double p1 = 1.0 - a1 - a2 - a3;
        if (p1 <= 0.0) return false;

        const double pMinus1 = 1.0 + a1 - a2 - a3;
        if (pMinus1 <= 0.0) return false;

        if (std::fabs(a3) >= 1.0) return false;

        const double lhs = std::fabs(a3 * a3 - 1.0);
        const double rhs = std::fabs(a3 * a2 - a1);
        if (lhs <= rhs) return false;

        return true;
    }

    static std::string reasonIfUnstable(double a1, double a2, double a3)
    {
        if (isStable(a1, a2, a3)) return "";

        if (1.0 - a1 - a2 - a3 <= 0.0)
            return "P(1) <= 0: root outside unit circle (z >= 1)";
        if (1.0 + a1 - a2 - a3 <= 0.0)
            return "P(-1) <= 0: root outside unit circle (z <= -1)";
        if (std::fabs(a3) >= 1.0)
            return "|a3| >= 1: product of roots outside unit circle";
        return "Jury condition violated: |a3^2 - 1| <= |a3*a2 - a1|";
    }
};