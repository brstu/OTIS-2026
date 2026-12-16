/**
 * @file ControlLoop.h
 * @brief Замкнутый контур управления и два режима симуляции (А и Б).
 */
#pragma once

#include <cstddef>
#include <vector>

#include "PidController.h"
#include "Plant.h"

/// @brief Режим проведения симуляции.
enum class SimulationMode {
    FixedSteps,        ///< режим А: ровно n шагов
    UntilSteadyState   ///< режим Б: до тех пор, пока |e| не станет не больше epsilon
};

/// @brief Настройки симуляции.
struct LoopConfig {
    SimulationMode mode = SimulationMode::FixedSteps;  ///< режим симуляции
    std::size_t steps = 100;       ///< режим А: число шагов n (не менее 1)
    double epsilon = 0.01;         ///< режим Б: допустимая абсолютная ошибка (больше 0)
    std::size_t maxSteps = 10000;  ///< режим Б: предохранитель от бесконечного цикла
    double dt = 0.1;               ///< шаг дискретизации, с
};

/// @brief Результат симуляции: таблица значений по шагам.
struct LoopResult {
    std::vector<double> time;      ///< время t(k) = k*dt
    std::vector<double> setpoint;  ///< заданное значение w(k)
    std::vector<double> output;    ///< регулируемая величина y(k)
    std::vector<double> control;   ///< управляющее воздействие u(k)
    std::vector<double> error;     ///< ошибка e(k) = w(k) - y(k)
    bool settled = false;          ///< режим Б: достигнут установившийся режим
    bool diverged = false;         ///< выход перестал быть конечным числом

    /// @return число записанных шагов.
    std::size_t size() const { return time.size(); }
};

/**
 * @brief Моделирует замкнутую САУ: регулятор -> объект -> обратная связь.
 *
 * На шаге k: e(k) = w - y(k); u(k) = controller.update(e(k)); y(k+1) = plant.step(u(k)).
 *
 * - Режим А выполняет ровно config.steps шагов.
 * - Режим Б останавливается на первом шаге, где |e(k)| <= epsilon (на этом шаге
 *   управление уже не вычисляется, в таблице остаётся предыдущее u), либо
 *   после maxSteps шагов (тогда settled = false).
 *
 * @param plant объект управления (его начальный выход y(0) берётся из plant.output()).
 * @param controller регулятор.
 * @param setpoint заданное значение w (например, температура).
 * @param config настройки симуляции.
 * @return таблица значений по шагам.
 * @throws std::invalid_argument при некорректных настройках или нечисловом setpoint.
 */
LoopResult runControlLoop(IPlant& plant, IController& controller,
                          double setpoint, const LoopConfig& config);
