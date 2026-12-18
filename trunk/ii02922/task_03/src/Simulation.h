#pragma once

#include <iosfwd>
#include <stdexcept>
#include <string>
#include <vector>

#include "Model.h"
#include "PIDController.h"

/**
 * @file Simulation.h
 * @brief Симуляция замкнутой системы «объект + ПИД-регулятор».
 */

/// Ошибка ЛР3: некорректные данные или невозможность сохранить результаты.
class SimulationError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

/// Режим проведения симуляции.
enum class SimulationMode {
    FixedSteps,  ///< Режим А: фиксированное число шагов n.
    UntilError   ///< Режим Б: до достижения @f$|e| < \varepsilon@f$.
};

/// Параметры запуска симуляции.
struct SimulationRequest {
    double setpoint = 1.0;                  ///< Задание @f$w@f$.
    SimulationMode mode = SimulationMode::FixedSteps;  ///< Режим А/Б.
    int steps = 50;                         ///< Число шагов для режима А.
    double epsilon = 0.05;                  ///< Порог @f$\varepsilon@f$ (режим Б и критерий качества).
    int maxSteps = 100000;                  ///< Аварийный предел шагов для режима Б.
    double dt = 1.0;                        ///< Шаг интегрирования объекта.
};

/// Одна строка таблицы переходного процесса.
struct SimulationSample {
    int tau = 0;          ///< Номер шага (дискретное время).
    double setpoint = 0;  ///< Задание @f$w@f$.
    double error = 0;     ///< Ошибка @f$e(\tau)=w-y(\tau)@f$.
    double control = 0;   ///< Управление @f$u(\tau)@f$.
    double output = 0;    ///< Выход объекта @f$y(\tau)@f$.
};

/// Показатели качества переходного процесса.
struct QualityMetrics {
    double overshootPercent = 0.0;  ///< Перерегулирование, %.
    int settlingStep = 0;           ///< Шаг входа в зону @f$|e|\le\varepsilon@f$ (навсегда).
    double settlingTime = 0.0;      ///< Время переходного процесса, @f$\tau\Delta t@f$.
    double steadyError = 0.0;       ///< Ошибка в конце моделирования @f$|w-y_N|@f$.
    double iae = 0.0;               ///< Интегральная абсолютная ошибка @f$\sum|e|\Delta t@f$.
    double maxOutput = 0.0;         ///< Максимум @f$y@f$ за переходный процесс.
    double finalOutput = 0.0;       ///< Конечное значение @f$y@f$.
    bool settled = false;           ///< Уложилась ли ошибка в @f$\varepsilon@f$ к концу.
    int steps = 0;                  ///< Число выполненных интервалов.
};

/// Результат моделирования замкнутой системы.
struct SimulationResult {
    std::vector<SimulationSample> samples;  ///< Таблица переходного процесса.
    bool stoppedByEpsilon = false;  ///< Остановлен ли режим Б по @f$|e|<\varepsilon@f$.
    int stepsExecuted = 0;          ///< Число шагов объекта.
    QualityMetrics metrics;         ///< Показатели качества.

    /// Вывести таблицу в строгом табличном виде в поток.
    void printTable(std::ostream& os) const;

    /// Сохранить таблицу в CSV-файл с разделителем `;`.
    /// @throws std::runtime_error Если файл не удалось открыть.
    void writeCsv(const std::string& path) const;
};

/**
 * @brief Проверить путь к файлу результата.
 *
 * Оставляет только символы из фиксированного разрешённого набора (латиница,
 * цифры, точка, дефис, подчёркивание, разделители каталогов и двоеточие) и
 * запрещает переходы вида `..`.
 * @throws std::runtime_error Если путь пуст или содержит недопустимые символы.
 */
std::string safeOutputPath(const std::string& raw);

/**
 * @brief Моделирование замкнутой системы «объект - ПИД-регулятор».
 *
 * Перед запуском сбрасывает состояние объекта и регулятора. В каждой строке
 * таблицы фиксируются задание, ошибка, управление и текущий выход объекта:
 * @f[
 *   e(\tau)=w-y(\tau),\quad u(\tau)=\mathrm{PID}\bigl(e(\tau)\bigr),
 * \quad y(\tau+1)=G_O\bigl(u(\tau),\Delta t\bigr).
 * @f]
 *
 * В режиме А выполняется ровно @f$n@f$ шагов объекта (строки @f$\tau=0\ldots n@f$).
 * В режиме Б цикл останавливается в первом же такте, где
 * @f$|e(\tau)|<\varepsilon@f$ (строка с этим тактом также сохраняется).
 */
class ClosedLoopSimulator {
public:
    /// Выполнить моделирование и вернуть таблицу и показатели качества.
    /// @throws std::invalid_argument При некорректных параметрах запроса.
    static SimulationResult run(Model& plant, PIDController& controller,
                                const SimulationRequest& request);

    /// Вычислить показатели качества по готовой таблице.
    static QualityMetrics computeMetrics(const std::vector<SimulationSample>& samples,
                                         double epsilon, double dt);

    /// Текстовое имя режима: "A (fixed steps)" или "B (until |e| < eps)".
    static std::string modeName(SimulationMode mode);
};
