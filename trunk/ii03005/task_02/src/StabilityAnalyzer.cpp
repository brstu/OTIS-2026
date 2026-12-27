#include "StabilityAnalyzer.h"

#include <array>
#include <charconv>
#include <cmath>
#include <string_view>

namespace {
constexpr double kTolerance = 1e-12;

bool isFiniteValue(double value) {
    return std::isfinite(value);
}

// Форматируем только числовые значения, независимо от локали и текста ввода.
std::string formatNumber(double value) {
    std::array<char, 32> buffer{};
    const auto result = std::to_chars(buffer.data(), buffer.data() + buffer.size(),
                                      value, std::chars_format::general, 6);
    if (result.ec != std::errc{}) {
        return "?";
    }
    return std::string(buffer.data(), result.ptr);
}

std::string formatRoot(std::complex<double> root) {
    return "(" + formatNumber(root.real()) + "," + formatNumber(root.imag()) + ")";
}

StabilityReport makeScalarReport(double pole, std::string_view criterion,
                                 std::string_view model_name) {
    StabilityReport report;
    report.characteristic_roots.emplace_back(pole, 0.0);
    report.criterion = criterion;

    if (!isFiniteValue(pole)) {
        report.asymptotically_stable = false;
        report.explanation = std::string(model_name) + ": коэффициенты должны быть конечными числами.";
        return report;
    }

    report.asymptotically_stable = std::abs(pole) < 1.0 - kTolerance;
    report.explanation = std::string(model_name) + ": полюс z = " + formatNumber(pole)
        + ", |z| = " + formatNumber(std::abs(pole))
        + (report.asymptotically_stable
            ? " < 1 — система асимптотически устойчива."
            : " >= 1 — система не является асимптотически устойчивой.");
    return report;
}
} // namespace

bool StabilityAnalyzer::isInsideUnitCircle(const std::complex<double>& root) noexcept {
    return std::isfinite(root.real()) && std::isfinite(root.imag())
        && std::abs(root) < 1.0 - kTolerance;
}

StabilityReport StabilityAnalyzer::analyzeModel18(double a1, double a2) {
    StabilityReport report;
    report.criterion = "Оба корня z^2 - a1*z - a2 = 0 должны удовлетворять |z| < 1.";

    if (!isFiniteValue(a1) || !isFiniteValue(a2)) {
        report.explanation = "Model 1.8: коэффициенты должны быть конечными числами.";
        return report;
    }

    // Комплексный квадратный корень корректно обрабатывает как действительный,
    // так и комплексно-сопряжённый набор корней.
    const std::complex<double> discriminant(a1 * a1 + 4.0 * a2, 0.0);
    const auto root_part = std::sqrt(discriminant);
    const std::complex<double> root1 = (a1 + root_part) / 2.0;
    const std::complex<double> root2 = (a1 - root_part) / 2.0;

    report.characteristic_roots = {root1, root2};
    report.asymptotically_stable =
        isInsideUnitCircle(root1) && isInsideUnitCircle(root2);

    report.explanation = "Model 1.8: корни z1 = " + formatRoot(root1)
        + ", z2 = " + formatRoot(root2)
        + (report.asymptotically_stable
            ? "; оба корня внутри единичного круга — система устойчива."
            : "; хотя бы один корень не внутри единичного круга — система неустойчива.");
    return report;
}

StabilityReport StabilityAnalyzer::analyzeModel23(double a) {
    return makeScalarReport(a, "Свободная динамика: z = a; требуется |a| < 1.",
                            "Model 2.3");
}

StabilityReport StabilityAnalyzer::analyzeModel33(double a, double dt) {
    if (!isFiniteValue(a) || !isFiniteValue(dt)) {
        StabilityReport report;
        report.criterion = "Для шага Эйлера требуется |1 - a*dt| < 1.";
        report.explanation = "Model 3.3: параметры должны быть конечными числами.";
        return report;
    }
    return makeScalarReport(1.0 - a * dt,
                            "Для явного шага Эйлера требуется |1 - a*dt| < 1.",
                            "Model 3.3");
}
