#include "StabilityAnalyzer.h"

#include <algorithm>
#include <cmath>
#include <ostream>

namespace {
    constexpr int kMaxIterations = 500;
    constexpr double kRootTolerance = 1e-14;
}

bool StabilityAnalyzer::juryCubic(double c2, double c1, double c0) {
    // P(z) = z^3 + c2*z^2 + c1*z + c0.  Необходимые и достаточные условия (Джури):
    //   1)  P(1)  > 0
    //   2) -P(-1) > 0
    //   3) |c0| < 1
    //   4) |c0^2 - 1| > |c0*c2 - c1|
    const double p_plus1 = 1.0 + c2 + c1 + c0;
    const double minus_p_minus1 = 1.0 - c2 + c1 - c0;
    const bool cond1 = p_plus1 > kEps;
    const bool cond2 = minus_p_minus1 > kEps;
    const bool cond3 = std::abs(c0) < 1.0 - kEps;
    const bool cond4 = (1.0 - c0 * c0) - std::abs(c0 * c2 - c1) > kEps;
    return cond1 && cond2 && cond3 && cond4;
}

std::vector<std::complex<double>> StabilityAnalyzer::rootsModel1_9(double a1, double a2, double a3) {
    using Complex = std::complex<double>;
    // Монический полином z^3 + c2*z^2 + c1*z + c0
    const double c2 = -a1;
    const double c1 = -a2;
    const double c0 = -a3;

    auto poly = [&](const Complex& z) { return ((z + c2) * z + c1) * z + c0; };

    std::vector<Complex> r = {Complex(1.0, 0.0), Complex(0.4, 0.9), Complex(-0.65, 0.72)};
    for (int it = 0; it < kMaxIterations; ++it) {
        double max_delta = 0.0;
        for (std::size_t i = 0; i < r.size(); ++i) {
            Complex denom(1.0, 0.0);
            for (std::size_t j = 0; j < r.size(); ++j) {
                if (i != j) {
                    denom *= (r[i] - r[j]);
                }
            }
            if (std::abs(denom) < 1e-300) {
                denom = Complex(1e-300, 0.0);
            }
            const Complex delta = poly(r[i]) / denom;
            r[i] -= delta;
            max_delta = std::max(max_delta, std::abs(delta));
        }
        if (max_delta < kRootTolerance) {
            break;
        }
    }
    return r;
}

double StabilityAnalyzer::spectralRadius(const std::vector<std::complex<double>>& roots) {
    double radius = 0.0;
    for (const auto& z : roots) {
        radius = std::max(radius, std::abs(z));
    }
    return radius;
}

StabilityReport StabilityAnalyzer::analyzeModel1_9(double a1, double a2, double a3) {
    StabilityReport rep;
    rep.stable = juryCubic(-a1, -a2, -a3);
    rep.spectral_radius = spectralRadius(rootsModel1_9(a1, a2, a3));
    return rep;
}

StabilityReport StabilityAnalyzer::analyzeModel2_3(double alpha) {
    StabilityReport rep;
    rep.spectral_radius = std::abs(alpha);
    rep.stable = rep.spectral_radius < 1.0 - kEps;
    return rep;
}

StabilityReport StabilityAnalyzer::analyzeModel3_7(double a, double dt) {
    StabilityReport rep;
    rep.spectral_radius = std::abs(1.0 - dt * std::exp(a));
    rep.stable = rep.spectral_radius < 1.0 - kEps;
    return rep;
}

bool StabilityAnalyzer::warnIfUnstable(std::ostream& os,
                                       const std::string& model_name,
                                       const StabilityReport& report) {
    if (report.stable) {
        return false;
    }
    os << "\n[WARNING] " << model_name << " is NOT asymptotically stable "
       << "(max |z| = " << report.spectral_radius << " >= 1). "
       << "The simulated process may diverge.\n";
    return true;
}
