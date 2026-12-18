#pragma once

#include <iosfwd>

#include "SimulationTable.h"

/// Печать таблицы переходного процесса в текстовом виде.
class TablePrinter {
public:
    static void print(std::ostream& os, const SimulationTable& table);
};
