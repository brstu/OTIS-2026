#include "StabilityAnalyzer.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <utility>

#include "Model.h"

namespace {

/// Корень в виде "0.8000" или "(-0.5000 + 0.8660i)".
std::string rootToText(const std::complex<double>& z) {
    std::ostringstream os;
    os << std::fixed << std::setprecision(4);
    const double re = z.real();
    if (const double im = z.imag(); std::fabs(im) < 5e-9) {
        os << re;
    } else {
        os << "(" << re << (im >= 0.0 ? " + " : " - ") << std::fabs(im)
           << "i)";
    }
    return os.str();
}

/// Модуль корня с фиксированной точностью.
std::string magnitudeToText(double value) {
    std::ostringstream os;
    os << std::fixed << std::setprecision(4) << value;
    return os.str();
}

/// Оставить в тексте отчёта только печатные символы из разрешённого набора.
std::string sanitizeReportText(const std::string& text) {
    static constexpr char kAllowed[] = R"( !"#$%&'()*+,-./0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ[\]^_`abcdefghijklmnopqrstuvwxyz{|}~абвгдеёжзийклмнопрстуфхцчшщъыьэюяАБВГДЕЁЖЗИЙКЛМНОПРСТУФХЦЧШЩЪЫЬЭЮЯ)";
    constexpr std::size_t kMaxLength = 256;
    std::string result;
    result.reserve(text.size());
    for (const char c : text) {
        if (result.size() >= kMaxLength) {
            break;
        }
        for (const char ok : kAllowed) {
            if (c == ok) {
                result.push_back(ok);
                break;
            }
        }
    }
    return result;
}

/// Предупреждение о неустойчивой модели (единый текст для отчёта).
constexpr const char* kDivergenceWarning =
    "!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!\n"
    "!!  ВНИМАНИЕ: ПРОЦЕСС РАСХОДИТСЯ!\n"
    "!!  Хотя бы один корень |z| >= 1 лежит вне единичной окружности.\n"
    "!!  Симуляция будет неустойчивой: скорректируйте коэффициенты.\n"
    "!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!";

}  // namespace

bool StabilityAnalyzer::isInsideUnitCircle(double z) {
    // Допуск 1e-12 компенсирует погрешность вычисления модулей комплексных
    // корней: например, для z^2 - z + 1 = 0 точный модуль равен 1, но
    // sqrt(p^2 - 4q) может дать 0.9999999999999999.
    constexpr double kBoundaryTolerance = 1e-12;
    return std::fabs(z) < 1.0 - kBoundaryTolerance;
}

bool StabilityAnalyzer::isStableFirstOrder(double a) {
    return isInsideUnitCircle(a);
}

bool StabilityAnalyzer::isStableSecondOrder(double p, double q) {
    // Критерий Джури для z^2 + p*z + q = 0.
    return (1.0 + p + q) > 0.0 && (1.0 - p + q) > 0.0 &&
           std::fabs(q) < 1.0;
}

std::vector<std::complex<double>> StabilityAnalyzer::firstOrderRoots(
    double a) {
    return {std::complex<double>(a, 0.0)};
}

std::vector<std::complex<double>> StabilityAnalyzer::secondOrderRoots(
    double p, double q) {
    // z = (-p +/- sqrt(p^2 - 4q)) / 2; sqrt от комплексного числа
    // корректно обрабатывает и отрицательный дискриминант.
    const std::complex<double> discriminant(p * p - 4.0 * q, 0.0);
    const std::complex<double> root = std::sqrt(discriminant);
    return {(-p + root) / 2.0, (-p - root) / 2.0};
}

StabilityReport StabilityAnalyzer::analyzeRoots(
    std::vector<std::complex<double>> roots, const std::string& criterion) {
    StabilityReport report;
    report.roots = std::move(roots);
    report.applicable = true;
    report.criterion =
        criterion.empty()
            ? "Все корни лежат внутри единичной окружности: |z| < 1"
            : criterion;

    report.maxMagnitude = 0.0;
    for (const std::complex<double>& z : report.roots) {
        report.maxMagnitude = std::max(report.maxMagnitude, std::abs(z));
    }
    report.margin = 1.0 - report.maxMagnitude;

    report.stable = true;
    for (const std::complex<double>& z : report.roots) {
        if (!isInsideUnitCircle(std::abs(z))) {
            report.stable = false;
        }
    }

    if (report.stable) {
        report.verdict =
            "модель устойчива: все корни внутри единичной окружности";
    } else {
        report.verdict =
            "модель НЕУСТОЙЧИВА: есть корни на границе или вне единичной "
            "окружности";
        report.warning = kDivergenceWarning;
    }
    return report;
}

StabilityReport StabilityAnalyzer::analyzeFirstOrder(double a) {
    return analyzeRoots(
        firstOrderRoots(a),
        "z - a = 0, корень z = a; условие устойчивости |z| = |a| < 1");
}

StabilityReport StabilityAnalyzer::analyzeSecondOrder(double p, double q) {
    return analyzeRoots(
        secondOrderRoots(p, q),
        "z^2 + p*z + q = 0; условие Джури |q| < 1 и |p| < 1 + q");
}

StabilityReport StabilityAnalyzer::analyzeModel(const Model& model) {
    if (!model.hasStabilityAnalysis()) {
        StabilityReport report;
        report.applicable = false;
        report.stable = true;
        report.criterion =
            "правая часть уравнения не зависит от выхода y, "
            "характеристического уравнения нет";
        report.verdict =
            "анализ устойчивости не применим: система нейтральна по выходу";
        return report;
    }
    return analyzeRoots(
        model.characteristicRoots(),
        "характеристическое уравнение модели; условие |z| < 1");
}

std::string StabilityAnalyzer::verdict(double a) {
    std::ostringstream os;
    os << std::fixed << std::setprecision(3);
    os << "|a| = " << std::fabs(a);
    if (isStableFirstOrder(a)) {
        os << " < 1 — процесс сходится (модель устойчива)";
    } else {
        os << " >= 1 — процесс расходится (модель НЕУСТОЙЧИВА)";
    }
    return os.str();
}

std::string StabilityAnalyzer::formatReport(const StabilityReport& report,
                                            const std::string& modelName) {
    std::ostringstream os;
    const std::string title =
        modelName.empty() ? std::string("Модель") : modelName;
    os << sanitizeReportText(title) << ": анализ устойчивости\n";
    os << "  Критерий: " << sanitizeReportText(report.criterion) << "\n";

    if (!report.applicable) {
        os << "  Вердикт: " << sanitizeReportText(report.verdict) << ".\n";
        return os.str();
    }

    os << "  Корни характеристического уравнения: ";
    if (report.roots.empty()) {
        os << "нет корней";
    } else {
        for (std::size_t i = 0; i < report.roots.size(); ++i) {
            if (i > 0) {
                os << ", ";
            }
            os << "z" << (i + 1) << " = "
               << rootToText(report.roots[i]) << " (|z" << (i + 1)
               << "| = " << magnitudeToText(std::abs(report.roots[i]))
               << ")";
        }
    }
    os << "\n";
    os << "  Максимальный модуль корня |z|max = "
       << magnitudeToText(report.maxMagnitude) << "\n";
    os << "  Запас устойчивости 1 - |z|max = "
       << magnitudeToText(report.margin) << "\n";
    os << "  Вердикт: " << sanitizeReportText(report.verdict) << ".\n";
    if (report.hasWarning()) {
        os << kDivergenceWarning << "\n";
    }
    return os.str();
}
