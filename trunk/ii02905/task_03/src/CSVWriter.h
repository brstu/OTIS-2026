
#pragma once

#include "Simulation.h"

#include <stdexcept>
#include <string>

class CsvWriteException : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class CSVWriter {
public:
    static void save(
        const std::string& filename,
        const std::vector<SimulationResult>& results
    );
};
