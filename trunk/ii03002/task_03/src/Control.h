/** @mainpage Управление температурой. Вариант 9
 * Запустите `run_all.bat` для выбора модели или `run_all.bat --demo` для опыта при 80 °C.
 * В режиме А программа выполняет заданное число шагов. В режиме Б она ожидает
 * пять последовательных измерений в пределах допуска.
 *
 * - pid::Experiment задаёт уставку, модель, коэффициенты и условие остановки.
 * - pid::simulate() соединяет pid::Controller с объектом из первой работы.
 * - pid::writeCsv() сохраняет измерения в results.csv для построения response.png.
 *
 * Один такт равен 0,1 с. Температура в таблице выражена в °C.
 */
/** @file Control.h
 *  @brief Дискретный ПИД-регулятор и моделирование температурного контура.
 */
#pragma once

#include <iosfwd>
#include <memory>
#include <optional>
#include <vector>
#include "Model.h"

namespace pid {
inline constexpr double period = 0.1;   ///< Длительность такта, с.
inline constexpr double scale = 100.0;  ///< Градусов Цельсия на единицу состояния.
inline constexpr int maxSteps = 100000; ///< Верхний предел длины записи.
inline constexpr int hold = 5;          ///< Число отсчётов подряд в полосе допуска.

/// Объекты варианта 9 в порядке вывода меню.
enum class Plant { linear = 1, nonlinear, differential };

/// Настройка регулятора для нормированной ошибки.
struct Gains {
    double kp; ///< Пропорциональный коэффициент.
    double ki; ///< Интегральный коэффициент, 1/с.
    double kd; ///< Дифференциальный коэффициент, с.
};

/// ПИД в приращениях с ограниченным выходом и нулевой начальной историей.
class Controller {
public:
    /// @param gains Конечные неотрицательные коэффициенты.
    explicit Controller(Gains gains);
    /// @param error Нормированная ошибка текущего отсчёта.
    /// @return Управление в диапазоне [0, 2].
    double update(double error);
private:
    Gains gain;
    double previous = 0.0;
    double older = 0.0;
    double control = 0.0;
};

/// Конечные параметры опыта. Без допуска выполняется ровно steps переходов.
struct Experiment {
    Plant plant;
    Gains gains;
    double target;                  ///< Уставка, °C.
    int steps;                      ///< Число шагов или предел для режима Б.
    std::optional<double> epsilon;   ///< Допустимая абсолютная ошибка, °C.
};

/// Один переход от предыдущего отсчёта к измерению на шаге k.
struct Sample {
    int k;             ///< Номер шага, начиная с нуля.
    double temperature;///< Температура в конце шага, °C.
    double command;    ///< Управление за прошедший интервал, для k=0 равно нулю.
};

/// Траектория с начальным измерением и признаком выполнения критерия Б.
struct Result {
    std::vector<Sample> samples;
    bool settled = false;
};

/// @return Название модели в обозначениях работы №1.
const char* label(Plant plant);
/// @return Результат последовательного подбора для выбранного объекта.
Gains preset(Plant plant);
/// Создаёт объект из работы №1. Для 1.9 проверяет корни методом из работы №2.
std::unique_ptr<Model> makePlant(Plant plant);
/// @throws std::invalid_argument Если параметры опыта недопустимы.
Result simulate(const Experiment& experiment);
/// Записывает измерения, параметры опыта и ошибку в формате CSV.
void writeCsv(std::ostream& out, const Experiment& experiment, const Result& result);
/// Выводит все отсчёты в компактной таблице с заголовками и единицами.
void writeTable(std::ostream& out, const Experiment& experiment, const Result& result);
} // namespace pid
