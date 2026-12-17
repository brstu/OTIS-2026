/**
 * @file simulation.hpp
 * @brief Замкнутая САУ: объект + ПИД-регулятор, режимы симуляции А и Б, вывод результатов.
 */
#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "pid.hpp"
#include "plant.hpp"

namespace pidlab {

/// Режим симуляции.
enum class SimMode {
    FixedSteps,  ///< Режим А: фиксированное число шагов n
    UntilSettled ///< Режим Б: до достижения |e| <= epsilon
};

/// Настройки симуляции.
struct SimConfig {
    SimMode mode = SimMode::FixedSteps;
    std::size_t steps = 100;     ///< n — число шагов (режим А)
    double epsilon = 0.01;       ///< допустимая ошибка (режим Б)
    std::size_t holdSteps = 5;   ///< сколько шагов подряд |e| <= epsilon (режим Б)
    std::size_t maxSteps = 10000;///< защита от бесконечного цикла (режим Б)
    double setpoint = 20.0;      ///< заданное значение температуры w
    double dt = 1.0;             ///< шаг квантования, с
    double y0 = 0.0;             ///< начальная температура
};

/// Одна строка таблицы результатов.
struct SimRow {
    std::size_t k = 0;  ///< номер такта
    double t = 0.0;     ///< время, с
    double w = 0.0;     ///< заданное значение
    double y = 0.0;     ///< выход объекта
    double e = 0.0;     ///< ошибка w - y
    double u = 0.0;     ///< управляющее воздействие
};

/// Результат симуляции.
struct SimResult {
    std::vector<SimRow> rows;
    bool settled = false;  ///< true, если в режиме Б достигнута точность epsilon
};

/// Показатели качества переходного процесса.
struct Metrics {
    double overshootPercent = 0.0;  ///< перерегулирование, %
    double settlingTime = 0.0;      ///< время установления (зона 2 %), с; -1 если не наступило
    double steadyStateError = 0.0;  ///< установившаяся ошибка |e| на последнем такте
    double maxControl = 0.0;        ///< максимум управляющего воздействия
};

/**
 * @brief Выполнить симуляцию замкнутой системы.
 *
 * На каждом такте: e = w - y; u = PID(e); строка пишется в таблицу; y = Plant(u).
 * @param plant объект управления (будет сброшен в y0)
 * @param pid   регулятор (будет сброшен)
 * @param cfg   настройки симуляции
 */
SimResult runSimulation(Plant& plant, PidController& pid, const SimConfig& cfg);

/// @brief Рассчитать показатели качества по результатам симуляции.
Metrics computeMetrics(const SimResult& result, double setpoint);

/**
 * @brief Таблица результатов для вывода в консоль.
 * @param result результаты симуляции
 * @param step   печатать каждую step-ю строку (первая и последняя печатаются всегда)
 */
std::string formatTable(const SimResult& result, std::size_t step = 1);

/// @brief Записать результаты в CSV (разделитель «,»).
/// @return true при успешной записи
bool writeCsv(const SimResult& result, const std::string& path);

}  // namespace pidlab
