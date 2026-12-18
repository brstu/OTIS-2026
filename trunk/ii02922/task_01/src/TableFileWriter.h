#pragma once

#include <string>

#include "SimulationTable.h"

/// Сохранение таблицы переходного процесса в текстовый файл (табуляция).
class TableFileWriter {
public:
    static void write(const std::string& path, const SimulationTable& table);
};
