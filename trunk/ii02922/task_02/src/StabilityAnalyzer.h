#pragma once

#include <complex>
#include <string>
#include <vector>

class Model;

/**
 * @brief Результат анализа устойчивости дискретной модели.
 */
struct StabilityReport {
    bool applicable = true;   ///< Применим ли анализ к модели.
    bool stable = true;       ///< Все корни внутри единичной окружности.
    std::vector<std::complex<double>> roots;  ///< Корни на Z-плоскости.
    double maxMagnitude = 0.0;  ///< max |z_i|.
    double margin = 1.0;        ///< Запас устойчивости 1 - max |z_i|.
    std::string criterion;      ///< Текстовое описание критерия.
    std::string verdict;        ///< Заключение об устойчивости.
    std::string warning;        ///< Предупреждение (пусто, если устойчива).

    bool hasWarning() const { return !warning.empty(); }
};

/**
 * @brief Модуль анализа устойчивости дискретных моделей на Z-плоскости.
 *
 * Для линейной модели первого порядка
 *     y_{t+1} = a * y_t + b * u_t
 * характеристическое уравнение имеет вид z - a = 0, то есть z = a.
 * По критерию устойчивости дискретной системы все корни должны лежать
 * внутри единичной окружности Z-плоскости: |z| < 1.
 *
 * Для моделей второго порядка
 *     z^2 + p*z + q = 0
 * дополнительно реализован алгебраический критерий Джури:
 *     F(1) = 1 + p + q > 0,  F(-1) = 1 - p + q > 0,  |q| < 1.
 */
class StabilityAnalyzer {
public:
    /// Проверка |z| < 1 (строго внутри единичной окружности).
    static bool isInsideUnitCircle(double z);

    /// Проверка условия |a| < 1 (строгая устойчивость модели 1-го порядка).
    static bool isStableFirstOrder(double a);

    /// Критерий Джури для z^2 + p*z + q = 0.
    static bool isStableSecondOrder(double p, double q);

    /// Корни характеристического уравнения z - a = 0.
    static std::vector<std::complex<double>> firstOrderRoots(double a);

    /// Корни характеристического уравнения z^2 + p*z + q = 0.
    static std::vector<std::complex<double>> secondOrderRoots(double p, double q);

    /// Анализ по готовому набору корней.
    static StabilityReport analyzeRoots(
        std::vector<std::complex<double>> roots,
        const std::string& criterion = {});

    /// Анализ модели первого порядка: z = a, критерий |a| < 1.
    static StabilityReport analyzeFirstOrder(double a);

    /// Анализ модели второго порядка z^2 + p*z + q = 0.
    static StabilityReport analyzeSecondOrder(double p, double q);

    /// Анализ конкретной модели через её характеристические корни.
    static StabilityReport analyzeModel(const Model& model);

    /// Текстовое заключение об устойчивости для модели первого порядка.
    static std::string verdict(double a);

    /// Многострочный отчёт для печати в консоль.
    static std::string formatReport(const StabilityReport& report,
                                    const std::string& modelName);
};
