/**
 * @file simulator.h
 * @brief Модуль проведения симуляции замкнутой САУ с ПИД-регулятором и экспорта данных.
 * @author Стельмашук А. К. (ii03024)
 * @date 2026
 */

#ifndef SIMULATOR_H
#define SIMULATOR_H

#include <vector>
#include <string>
#include "model.h"
#include "pid_controller.h"

/**
 * @struct SimulationStep
 * @brief Структура для хранения параметров одного дискретного шага симуляции.
 */
struct SimulationStep {
    int step;         ///< Номер шага квантования \f$\tau\f$.
    double time;      ///< Модельное время \f$t = \tau \cdot \Delta t\f$.
    double setpoint;  ///< Заданное значение (уставка) \f$w(\tau)\f$.
    double output;    ///< Текущий выход объекта управления \f$y(\tau)\f$.
    double error;     ///< Ошибка регулирования \f$e(\tau) = w(\tau) - y(\tau)\f$.
    double control;   ///< Управляющее воздействие регулятора \f$u(\tau)\f$.
};

/**
 * @class Simulator
 * @brief Управляет замкнутым контуром симуляции в Режиме А и Режиме Б, а также сохраняет CSV.
 */
class Simulator {
public:
    /**
     * @brief Режим А: моделирование в течение фиксированного числа шагов @p steps.
     * @param model Ссылка на объект управления.
     * @param pid Ссылка на ПИД-регулятор.
     * @param setpoint Целевое значение (уставка) w.
     * @param steps Число шагов моделирования n.
     * @param dt Шаг квантования по времени.
     * @param y0 Начальное выходное значение объекта y(0).
     * @return Вектор записей по каждому такту симуляции.
     */
    static std::vector<SimulationStep> runFixedSteps(
        Model& model,
        PIDController& pid,
        double setpoint,
        int steps,
        double dt = 0.1,
        double y0 = 0.0
    );

    /**
     * @brief Режим Б: моделирование до входа ошибки в допуск |e(tau)| <= epsilon.
     * @param model Ссылка на объект управления.
     * @param pid Ссылка на ПИД-регулятор.
     * @param setpoint Целевое значение (уставка) w.
     * @param epsilon Допустимая абсолютная ошибка регулирования.
     * @param dt Шаг квантования по времени.
     * @param settle_window Число последовательных шагов внутри допуска для подтверждения сходимости.
     * @param max_steps Предельное число шагов для защиты от зацикливания/расходимости.
     * @param y0 Начальное выходное значение объекта y(0).
     * @return Вектор записей по каждому такту симуляции.
     */
    static std::vector<SimulationStep> runUntilSteadyState(
        Model& model,
        PIDController& pid,
        double setpoint,
        double epsilon,
        double dt = 0.1,
        int settle_window = 5,
        int max_steps = 5000,
        double y0 = 0.0
    );

    /**
     * @brief Сохраняет историю симуляции в CSV-файл с заголовком столбцов.
     * @param filename Путь к создаваемому CSV-файлу.
     * @param data Вектор результатов симуляции.
     * @return @c true при успешной записи файла, иначе @c false.
     */
    static bool exportToCSV(const std::string& filename, const std::vector<SimulationStep>& data);
};

#endif // SIMULATOR_H
