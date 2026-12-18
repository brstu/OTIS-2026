#pragma once

/// @file stability.h
/// @brief Проверка устойчивости линейной дискретной модели 1.8 по корням характеристического уравнения.

#include <cmath>
#include <iomanip>
#include <ostream>

/// @brief Проверяет устойчивость модели 1.8: z^2 - a1*z - a2 = 0 (все |z_i| < 1).
/// @param a1 Коэффициент при y(t).
/// @param a2 Коэффициент при y(t-1).
/// @return true, если все корни лежат строго внутри единичной окружности.
inline bool stable18(double a1, double a2) {
    if (const double disc = a1 * a1 + 4.0 * a2; disc >= 0.0) {
        const double sqrtD = std::sqrt(disc);
        const double z1 = std::fabs((a1 + sqrtD) / 2.0);
        const double z2 = std::fabs((a1 - sqrtD) / 2.0);
        return (z1 < 1.0) && (z2 < 1.0);
    }
    const double mod = std::sqrt(-a2);
    return mod < 1.0;
}

/// @brief Выводит корни характеристического уравнения модели 1.8 и вердикт об устойчивости.
inline void printStabilityCheck(double a1, double a2, std::ostream& out) {
    out << std::fixed << std::setprecision(4);
    out << "Характеристическое уравнение: z^2 - (" << a1 << ")*z - (" << a2 << ") = 0\n";

    if (const double disc = a1 * a1 + 4.0 * a2; disc >= 0.0) {
        const double sqrtD = std::sqrt(disc);
        const double z1 = (a1 + sqrtD) / 2.0;
        const double z2 = (a1 - sqrtD) / 2.0;
        out << "Корни: z1 = " << z1 << " (|z1| = " << std::fabs(z1) << "), "
            << "z2 = " << z2 << " (|z2| = " << std::fabs(z2) << ")\n";
    } else {
        const double re = a1 / 2.0;
        const double im = std::sqrt(-disc) / 2.0;
        const double mod = std::hypot(re, im);
        out << "Комплексно-сопряжённые корни: z1,2 = " << re << " +- j" << im
            << " (|z| = " << mod << ")\n";
    }

    if (stable18(a1, a2)) {
        out << "Вердикт: объект УСТОЙЧИВ (все корни внутри единичного круга).\n";
    } else {
        out << "Вердикт: объект НЕУСТОЙЧИВ (есть корни с |z| >= 1).\n";
    }
}