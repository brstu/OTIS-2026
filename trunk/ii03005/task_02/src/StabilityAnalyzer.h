#pragma once

#include <complex>
#include <string>
#include <vector>

// Проверяет асимптотическую устойчивость выбранной модели.
enum class DynamicModelKind {
    Linear18,
    DeadZone23,
    Euler33
};

struct StabilityReport {
    bool asymptotically_stable{false};
    std::vector<std::complex<double>> characteristic_roots;
    std::string criterion;
    std::string explanation;
};

class StabilityAnalyzer {
public:
    // Model 1.8: y[k] = a1*y[k-1] + a2*y[k-2] + ...
    // Корни z^2 - a1*z - a2 = 0 должны строго лежать внутри единичного круга.
    static StabilityReport analyzeModel18(double a1, double a2);

    // Model 2.3: свободная динамика y[k] = a*y[k-1].
    static StabilityReport analyzeModel23(double a);

    // Model 3.3 реализована явным методом Эйлера:
    // y[k+1] = (1-a*dt)y[k] + b*dt*u[k].
    static StabilityReport analyzeModel33(double a, double dt);

    static bool isInsideUnitCircle(const std::complex<double>& root) noexcept;
};
