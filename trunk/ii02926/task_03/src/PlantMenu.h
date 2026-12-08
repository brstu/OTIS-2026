/**
 * @file PlantMenu.h
 * @brief Консольные диалоги: выбор объекта управления, настройка регулятора
 *        и параметров симуляции.
 *
 * Для ввода используются readDouble/readInt/readChoice из ЛР №2
 * (ConsoleInput.h). Пустая строка или нечисловой ввод подставляют значение по
 * умолчанию, закрытый поток ввода приводит к исключению InputClosed.
 */
#ifndef OTIS_II02926_TASK03_PLANT_MENU_H
#define OTIS_II02926_TASK03_PLANT_MENU_H

#include <iosfwd>
#include <memory>

#include "ClosedLoop.h"
#include "Model.h"
#include "PidController.h"

/** @brief Выбранный пользователем объект управления. */
struct PlantSetup {
    std::unique_ptr<Model> model;  ///< Объект; пустой указатель - пользователь отказался.
    double initialOutput = 0.0;    ///< Выход объекта до первого такта @f$ y_0 @f$.
    bool controllable = true;      ///< false, если выход не зависит от управления (модель 3.1).
};

/**
 * @brief Меню выбора одной из трёх моделей варианта 7 и ввод её параметров.
 *
 * Меню: 1 - Model 1.7, 2 - Model 2.9, 3 - Model 3.1.
 * После ввода параметров печатается предупреждение об устойчивости
 * (Model::stabilityWarning()). Для неустойчивого объекта (Model::isStable()
 * равно false) спрашивается подтверждение Y/N; ответ по умолчанию - N.
 *
 * @param in  Поток ввода.
 * @param out Поток вывода.
 * @return Выбранный объект; при отказе от неустойчивого объекта поле @c model пустое.
 * @throws InputClosed если поток ввода закончился.
 */
PlantSetup selectPlant(std::istream& in, std::ostream& out);

/**
 * @brief Ввод параметров ПИД-регулятора @f$ K_p, K_i, K_d, \Delta t, u_{min}, u_{max} @f$.
 *
 * Значения по умолчанию: 0.5 / 0.5 / 0.2, @f$ \Delta t = 1 @f$, пределы [-20; 20].
 * Запрос повторяется, пока @f$ \Delta t \le 0 @f$ или @f$ u_{min} \ge u_{max} @f$.
 *
 * @param in  Поток ввода.
 * @param out Поток вывода.
 * @return Корректные параметры регулятора.
 * @throws InputClosed если поток ввода закончился.
 */
PidController::Config readPidConfig(std::istream& in, std::ostream& out);

/**
 * @brief Ввод уставки и выбор режима симуляции.
 *
 * Режим А: число тактов @f$ n \in [1; 100000] @f$ (по умолчанию 20).
 * Режим Б: допуск @f$ \varepsilon > 0 @f$ (по умолчанию 0.05).
 *
 * @param in            Поток ввода.
 * @param out           Поток вывода.
 * @param initialOutput Выход объекта до первого такта (берётся из PlantSetup).
 * @return Параметры симуляции.
 * @throws InputClosed если поток ввода закончился.
 */
SimParams readSimParams(std::istream& in, std::ostream& out, double initialOutput);

#endif // OTIS_II02926_TASK03_PLANT_MENU_H
