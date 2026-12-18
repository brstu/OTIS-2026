#pragma once

#include "InputSignal.h"
#include "Model.h"
#include "SimulationError.h"
#include "SimulationTable.h"

/**
 * @brief Движок симуляции: прогоняет модель через входной сигнал.
 *
 * Возвращает таблицу SimulationTable, которую затем можно напечатать
 * (TablePrinter) или сохранить в файл (TableFileWriter).
 */
class Simulator {
public:
    Simulator(Model& model, const InputSignal& signal, double dt = 0.1);

    /// Выполнить steps шагов и вернуть таблицу из steps + 1 строки.
    SimulationTable run(int steps);

    /// Шаг интегрирования, с которым работает симулятор.
    double dt() const noexcept { return dt_; }

private:
    Model& model_;
    const InputSignal& signal_;
    double dt_;
};
