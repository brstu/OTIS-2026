/**
 * @file ClosedLoop.h
 * @brief Замкнутая САУ «ПИД-регулятор + объект управления»: режимы А и Б,
 *        таблица результатов и экспорт в CSV.
 *
 * Объект управления - любой наследник Model из ЛР №2 (Model1_7, Model2_9,
 * Model3_1): такт симуляции - Model::next(u), сброс - Model::reset().
 *
 * Строка таблицы с номером t содержит:
 *  - w    - уставку;
 *  - e(t) - ошибку @f$ w - y_t @f$ ДО шага;
 *  - u(t) - управление, выданное регулятором на этом такте;
 *  - y(t) - выход объекта ПОСЛЕ шага, то есть @f$ y_{t+1} @f$.
 */
#ifndef OTIS_II02926_TASK03_CLOSED_LOOP_H
#define OTIS_II02926_TASK03_CLOSED_LOOP_H

#include <iosfwd>
#include <string>
#include <vector>

#include "Model.h"
#include "PidController.h"

/** @brief Режим проведения симуляции. */
enum class SimMode {
    FixedSteps,   ///< Режим А: ровно @c steps тактов.
    UntilSettled  ///< Режим Б: до выполнения @f$ |e_t| < \varepsilon @f$.
};

/** @brief Одна строка результата: такт и значения переменных контура. */
struct SimRow {
    int t = 0;        ///< Номер такта, с нуля.
    double w = 0.0;   ///< Уставка.
    double e = 0.0;   ///< Ошибка @f$ w - y_t @f$ до шага.
    double u = 0.0;   ///< Управляющее воздействие на этом такте.
    double y = 0.0;   ///< Выход объекта после шага.
};

/** @brief Параметры симуляции. */
struct SimParams {
    SimMode mode = SimMode::FixedSteps; ///< Режим А или Б.
    double setpoint = 0.0;              ///< Уставка @f$ w @f$ (конечное число).
    double initialOutput = 0.0;         ///< Выход объекта до первого такта @f$ y_0 @f$.
    int steps = 20;                     ///< Режим А: число тактов @f$ n \ge 1 @f$.
    double eps = 0.05;                  ///< Режим Б: допуск @f$ \varepsilon > 0 @f$.
    int maxSteps = 100000;              ///< Режим Б: предельное число тактов (защита от зацикливания).
};

/** @brief Результат симуляции. */
struct SimResult {
    std::vector<SimRow> rows;  ///< Все выполненные такты по порядку.
    bool reached = false;      ///< Режим Б: условие @f$ |e| < \varepsilon @f$ выполнено.
    bool diverged = false;     ///< Выход объекта перестал быть конечным числом.
};

/**
 * @brief Проводит симуляцию замкнутого контура.
 *
 * Перед стартом вызывает Model::reset() и PidController::reset().
 * Режим Б: на каждом такте ошибка проверяется ДО шага; такт, на котором
 * условие выполнено, входит в результат, после него цикл завершается.
 * При нечисловом выходе объекта строка с этим тактом сохраняется, а
 * симуляция останавливается с флагом @c diverged.
 *
 * @param plant Объект управления.
 * @param pid   Регулятор.
 * @param params Параметры симуляции.
 * @return Таблица тактов и признаки завершения.
 * @throws std::invalid_argument если параметры некорректны
 *         (нечисловая уставка или y0, steps < 1, eps <= 0, maxSteps < 1).
 */
SimResult runClosedLoop(Model& plant, PidController& pid, const SimParams& params);

/**
 * @brief Печатает результат строгой таблицей @c t, @c w, @c e(t), @c u(t), @c y(t).
 * @param out  Поток вывода.
 * @param rows Строки результата.
 *
 * Колонки: t - ширина 5, остальные - 12, четыре знака после запятой.
 * Состояние форматирования потока после вызова восстанавливается.
 */
void printTable(std::ostream& out, const std::vector<SimRow>& rows);

/**
 * @brief Сохраняет результат в CSV с разделителем «;» и заголовком @c t;w;e;u;y.
 * @param path Путь к файлу (перезаписывается).
 * @param rows Строки результата.
 * @return true, если файл создан и записан без ошибок.
 */
bool saveCsv(const std::string& path, const std::vector<SimRow>& rows);

/**
 * @brief Формирует итоговое сообщение о завершении симуляции.
 * @param params Параметры, с которыми проводилась симуляция.
 * @param result Полученный результат.
 * @return Строка без перевода строки в конце.
 */
std::string describeResult(const SimParams& params, const SimResult& result);

#endif // OTIS_II02926_TASK03_CLOSED_LOOP_H
