#pragma once

#include <complex>
#include <string>
#include <vector>

/**
 * @brief Абстрактный базовый класс модели объекта управления.
 *
 * Каждая конкретная модель реализует один шаг дискретной симуляции.
 * Состояние хранится внутри модели и сбрасывается методом reset().
 *
 * По сравнению с лабораторной работой №1 интерфейс расширен:
 *   - characteristicRoots() возвращает все корни характеристического
 *     уравнения на Z-плоскости (в общем случае комплексные);
 *   - hasStabilityAnalysis() сообщает, применим ли анализ устойчивости;
 *   - output() и steadyState() позволяют тестировать модель без
 *     дублирования логики симуляции.
 */
class Model {
public:
    virtual ~Model() = default;

    /// Сбросить внутреннее состояние модели в начальное (y = 0).
    virtual void reset() = 0;

    /// Выполнить один шаг симуляции и вернуть новое значение выхода y.
    virtual double step(double u, double dt) = 0;

    /// Человекочитаемое имя модели, например "Model 1.1".
    virtual std::string name() const = 0;

    /// Строка с уравнением модели для вывода в консоль и отчёт.
    virtual std::string equation() const = 0;

    /// Устойчива ли модель при текущих коэффициентах (быстрая проверка).
    virtual bool isStable() const { return true; }

    /// Корень характеристического уравнения (для моделей первого порядка).
    virtual double characteristicRoot() const { return 0.0; }

    /// Все корни характеристического уравнения на Z-плоскости.
    virtual std::vector<std::complex<double>> characteristicRoots() const {
        return {};
    }

    /// Применим ли анализ устойчивости к данной модели.
    virtual bool hasStabilityAnalysis() const { return false; }

    /// Текущее состояние (выход модели).
    virtual double output() const { return 0.0; }

    /// Аналитическое установившееся значение при постоянном входе u.
    /// Возвращает NaN, если конечного равновесия не существует.
    virtual double steadyState(double) const { return 0.0; }
};
