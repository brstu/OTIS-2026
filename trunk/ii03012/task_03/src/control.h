#pragma once
/// @file control.h
/// @brief Дискретный ПИД-регулятор и замкнутый контур моделей варианта 4.
#include "Model.h"
#include <cstddef>
#include <memory>
#include <vector>

/// Настройки регулятора в параллельной форме.
struct Gains {
    double kp; ///< Пропорциональное усиление.
    double ki; ///< Интегральное усиление.
    double kd; ///< Дифференциальное усиление.
};

/// Регулятор скорости изменения команды. Начальные ошибки и команда равны нулю.
class Controller {
public:
    /// dt задаёт период измерения, limit задаёт верхнюю границу команды нагревателя.
    Controller(Gains gains, double dt, double limit);
    /// Рассчитать и запомнить команду по текущей ошибке задания.
    double update(double error);
private:
    Gains gains_;
    double dt_;
    double limit_;
    double previous_ = 0;
    double older_ = 0;
    double output_ = 0;
};

/// Выбрать формулу объекта из первой лабораторной. dt используется моделью Эйлера.
std::unique_ptr<Model> makePlant(int index, double dt);

/// Режимы фиксированного горизонта и остановки по точности.
enum class Mode { Fixed, Tolerance };
/// Причина завершения: заданный горизонт, точность, предел шагов или расходимость.
enum class Stop { Horizon, Reached, Limit, Diverged };
/// Измерение после k шагов. applied — команда, приведшая к этому измерению.
struct Sample {
    int k; ///< Номер измерения.
    double time; ///< Время в секундах.
    double target; ///< Заданная температура.
    double temperature; ///< Выход объекта.
    double error; ///< Задание минус выход.
    double applied; ///< Команда предшествующего интервала.
};
/// Траектория с начальной точкой и явной причиной остановки.
struct Result {
    std::vector<Sample> samples; ///< Записанные измерения.
    Stop stop; ///< Причина окончания опыта.
};

/// Провести опыт от нулевого состояния. При расходимости сохранить последнюю допустимую точку.
Result simulate(Model& plant, Gains gains, Mode mode, double target, int steps, double epsilon, double dt);
