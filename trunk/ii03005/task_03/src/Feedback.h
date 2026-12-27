/** @file Feedback.h
 *  @brief Дискретное управление температурой объектов варианта 24.
 */
#pragma once

#include "Model.h"
#include "StabilityAnalyzer.h"
#include <memory>
#include <optional>
#include <vector>

namespace thermal {

/// Параметры пропорционального, интегрального и дифференциального каналов.
struct Gains {
    double kp; ///< Усиление по текущей ошибке.
    double ki; ///< Усиление интегрального канала.
    double kd; ///< Усиление дифференциального канала.
};

/// ПИД-регулятор с ограничением мощности нагревателя от 0 до 100 %.
class IncrementalPid {
public:
    /// Вычисляет коэффициенты разностного уравнения при периоде dt > 0.
    IncrementalPid(Gains gains, double dt);
    /// @return Мощность на следующем интервале по ошибке до шага.
    double command(double error);
private:
    double q0_;
    double q1_;
    double q2_;
    double previous_ = 0.0;
    double older_ = 0.0;
    double power_ = 0.0;
};

/// Модель ЛР №1 с результатом проверки свободной динамики из ЛР №2.
struct Plant {
    const char* name; ///< Номер модели.
    double dt; ///< Шаг интегрирования и период управления в секундах.
    Gains tuning; ///< Начальные настройки регулятора.
    StabilityReport stability; ///< Устойчивость объекта без обратной связи.
    std::unique_ptr<Model> object; ///< Состояние объекта управления.
};

/// Создаёт независимый экземпляр выбранного объекта с температурой initial.
Plant makePlant(DynamicModelKind kind, double initial);

/// При отсутствии epsilon выполняется ровно steps шагов, иначе steps задаёт предел.
struct Experiment {
    double target; ///< Уставка температуры, °C.
    int steps; ///< Максимальное число воздействий.
    std::optional<double> epsilon; ///< Допуск по модулю ошибки, °C.
};

/// Состояние в конце интервала. В начальной строке мощность равна нулю.
struct Reading {
    double power; ///< Воздействие на прошедшем интервале, %.
    double temperature; ///< Температура на его правой границе, °C.
    double error; ///< Невязка после шага, °C.
};

/// @brief Выполняет эксперимент и возвращает начальное состояние и все шаги.
/// @param plant Объект, состояние которого изменяется при расчёте.
/// @param gains Настройки ПИД-регулятора.
/// @param request Уставка и условие остановки.
/// @throws std::invalid_argument При некорректных параметрах.
std::vector<Reading> simulate(Plant& plant, Gains gains, const Experiment& request);

} // namespace thermal
