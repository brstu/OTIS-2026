/**
 * @file plant.hpp
 * @brief Модели объектов управления (Plant) — вариант 2 из лабораторной работы №1.
 *
 * Реализованы три модели температуры:
 *  - линейная модель 1.2 с запаздыванием управления;
 *  - нелинейная модель 2.4 (косинус и логарифм);
 *  - дифференциальная модель 3.6 (кубическая динамика), решаемая явным методом Эйлера.
 */
#pragma once

#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace pidlab {

/// Тип объекта управления.
enum class PlantType { Linear, Nonlinear, Ode };

/**
 * @brief Абстрактный объект управления.
 *
 * Объект принимает управляющее воздействие u и возвращает новое значение
 * регулируемой величины y (температуры) на следующем такте.
 */
class Plant {
public:
    virtual ~Plant() = default;

    /**
     * @brief Выполнить один такт моделирования.
     * @param u управляющее воздействие на текущем такте
     * @return значение выходной величины y на следующем такте
     */
    virtual double step(double u) = 0;

    /**
     * @brief Сбросить состояние объекта.
     * @param y0 начальное значение выходной величины
     */
    virtual void reset(double y0) = 0;

    /// @return текущее значение выходной величины y
    virtual double output() const = 0;

    /// @return читаемое имя модели
    virtual std::string name() const = 0;
};

/**
 * @brief Линейная модель 1.2 — запаздывание управления:
 * \f$ y_{\tau+1} = a\,y_\tau + b\,u_{\tau-k},\ k \ge 1 \f$.
 * Значения управления до появления доступного отсчёта считаются нулевыми.
 */
class DelayedLinearPlant : public Plant {
public:
    /// @param a коэффициент инерции
    /// @param b коэффициент передачи управления
    /// @param delay запаздывание k (k >= 1), иначе std::invalid_argument
    explicit DelayedLinearPlant(double a = 0.9, double b = 0.1, int delay = 2);
    double step(double u) override;
    void reset(double y0) override;
    double output() const override;
    std::string name() const override;

private:
    double a_;
    double b_;
    int delay_;
    double y_ = 0.0;
    std::vector<double> inputs_;  ///< история управляющих воздействий u_0..u_tau
};

/**
 * @brief Нелинейная модель 2.4:
 * \f$ y_{\tau+1} = a\,y_\tau\cos(y_\tau) + b\ln(1+|u_\tau|) \f$.
 */
class LogCosPlant : public Plant {
public:
    /// @param a коэффициент при y·cos(y)
    /// @param b коэффициент при ln(1+|u|)
    explicit LogCosPlant(double a = 0.03, double b = 7.0);
    double step(double u) override;
    void reset(double y0) override;
    double output() const override;
    std::string name() const override;

private:
    double a_;
    double b_;
    double y_ = 0.0;
};

/**
 * @brief Дифференциальная модель 3.6: \f$ \dot y = a\,y^3 + b\,u \f$,
 * явный метод Эйлера: \f$ y_{\tau+1} = y_\tau + \Delta t\,(a y_\tau^3 + b u_\tau) \f$.
 */
class CubicOdePlant : public Plant {
public:
    /// @param a коэффициент кубического члена (для устойчивости a < 0)
    /// @param b коэффициент передачи управления
    /// @param dt шаг интегрирования (dt > 0), иначе std::invalid_argument
    explicit CubicOdePlant(double a = -1e-4, double b = 0.5, double dt = 1.0);
    double step(double u) override;
    void reset(double y0) override;
    double output() const override;
    std::string name() const override;

private:
    double a_;
    double b_;
    double dt_;
    double y_ = 0.0;
};

/// Коэффициенты модели (a, b и запаздывание k — только для линейной модели 1.2).
struct PlantCoefficients {
    double a = 0.0;
    double b = 0.0;
    int delay = 1;
};

/// @return коэффициенты модели по умолчанию (используются в отчёте ЛР №3)
PlantCoefficients defaultCoefficients(PlantType type);

/// Необязательные переопределения коэффициентов модели (из командной строки).
struct PlantOverrides {
    std::optional<double> a;
    std::optional<double> b;
    std::optional<int> delay;
};

/**
 * @brief Создать объект управления по типу.
 * @param type тип модели
 * @param dt   шаг моделирования (используется ДУ-моделью)
 * @param ov   переопределения коэффициентов (по умолчанию — значения модели)
 */
std::unique_ptr<Plant> makePlant(PlantType type, double dt = 1.0, const PlantOverrides& ov = {});

/// @brief Разобрать имя модели ("linear", "nonlinear", "ode").
/// @param text строка
/// @param[out] out результат
/// @return true, если имя распознано
bool parsePlantType(std::string_view text, PlantType& out);

}  // namespace pidlab
