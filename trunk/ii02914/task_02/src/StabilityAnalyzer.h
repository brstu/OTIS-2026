#pragma once
#include <complex>
#include <iosfwd>
#include <string>
#include <vector>

// Результат анализа устойчивости дискретной модели.
struct StabilityReport {
    bool stable = false;          // true  <=> все полюса строго внутри единичного круга
    double spectral_radius = 0.0; // max |z_i| по корням характеристического уравнения
};

// Анализ устойчивости на Z-плоскости.
//
//  Model 1.9:  y(k+1) = a1*y(k) + a2*y(k-1) + a3*y(k-2) + b1*u(k)
//              характеристическое уравнение:  z^3 - a1*z^2 - a2*z - a3 = 0
//  Model 2.3:  y(k+1) = alpha*y(k) + beta*deadzone(u)
//              характеристическое уравнение:  z - alpha = 0
//  Model 3.7:  y(k+1) = y(k) + dt*(-exp(a)*y(k) + b*u(k))   (метод Эйлера)
//              характеристическое уравнение:  z - (1 - dt*exp(a)) = 0
//
//  Дискретная система асимптотически устойчива <=> все корни |z_i| < 1.
//  Корень на окружности |z| = 1 (граница) считается НЕ устойчивым.
class StabilityAnalyzer {
public:
    // Допуск при сравнении с границей |z| = 1 (защита от ошибок округления).
    static constexpr double kEps = 1e-12;

    static StabilityReport analyzeModel1_9(double a1, double a2, double a3);
    static StabilityReport analyzeModel2_3(double alpha);
    static StabilityReport analyzeModel3_7(double a, double dt);

    // Устойчивость кубического полинома z^3 + c2*z^2 + c1*z + c0 по критерию Джури.
    static bool juryCubic(double c2, double c1, double c0);

    // Корни z^3 - a1*z^2 - a2*z - a3 = 0 (метод Дюрана-Кернера).
    static std::vector<std::complex<double>> rootsModel1_9(double a1, double a2, double a3);

    // max |z_i|.
    static double spectralRadius(const std::vector<std::complex<double>>& roots);

    // Печатает предупреждение, если система неустойчива.
    // Возвращает true, если предупреждение было выведено.
    static bool warnIfUnstable(std::ostream& os,
                               const std::string& model_name,
                               const StabilityReport& report);
};
