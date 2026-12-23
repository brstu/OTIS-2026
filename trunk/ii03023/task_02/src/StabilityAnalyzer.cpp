#include "StabilityAnalyzer.h"
#include <cmath>

StabilityAnalyzer::StabilityAnalyzer(double a1_val, double a2_val, double a3_val)
    : a1(a1_val), a2(a2_val), a3(a3_val) {}

std::vector<std::complex<double>> StabilityAnalyzer::getCharacteristicRoots() const {
    const double A = -a1;
    const double B = -a2;
    const double C = -a3;

    const double p = B - (A * A) / 3.0;
    const double q = (2.0 * A * A * A) / 27.0 - (A * B) / 3.0 + C;

    const std::complex<double> discriminant = std::pow(q / 2.0, 2) + std::pow(p / 3.0, 3);
    const std::complex<double> sqrt_disc = std::sqrt(discriminant);

    const std::complex<double> u_cubed = -q / 2.0 + sqrt_disc;
    std::complex<double> u = std::pow(u_cubed, 1.0 / 3.0);

    if (std::abs(u) < 1e-12) {
        const std::complex<double> v_cubed = -q / 2.0 - sqrt_disc;
        u = std::pow(v_cubed, 1.0 / 3.0);
    }

    const std::complex<double> omega(-0.5, std::sqrt(3.0) / 2.0);
    const std::complex<double> omega2(-0.5, -std::sqrt(3.0) / 2.0);
    const double shift = A / 3.0;

    std::vector<std::complex<double>> roots(3);
    if (std::abs(u) < 1e-12) {
        roots[0] = std::complex<double>(-shift, 0.0);
        roots[1] = std::complex<double>(-shift, 0.0);
        roots[2] = std::complex<double>(-shift, 0.0);
    } else {
        const std::complex<double> v = -p / (3.0 * u);
        roots[0] = u + v - shift;
        roots[1] = u * omega + v * omega2 - shift;
        roots[2] = u * omega2 + v * omega - shift;
    }

    return roots;
}

bool StabilityAnalyzer::isStable() const {
    const auto roots = getCharacteristicRoots();
    const double eps = 1e-9;
    for (const auto& z : roots) {
        if (std::abs(z) >= 1.0 - eps) {
            return false;
        }
    }
    return true;
}

bool StabilityAnalyzer::checkAndWarn(std::ostream& out) const {
    if (!isStable()) {
        out << "[WARNING] Система неустойчива! Корни характеристического уравнения "
            << "выходят за пределы единичного круга (|z| >= 1). Процесс будет расходиться!\n";
        return false;
    }
    return true;
}