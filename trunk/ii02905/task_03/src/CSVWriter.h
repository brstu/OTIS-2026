
#pragma once

#include "Simulation.h"

#include <stdexcept>
#include <string>

class CsvWriteException : public std::runtime_error {
public:
    explicit CsvWriteException(const std::string& message)
        : std::runtime_error(message) {
    }
};

class CSVWriter {
public:
    static void save(
        const std::string& filename,
        const std::vector<SimulationResult>& results
    );
};
