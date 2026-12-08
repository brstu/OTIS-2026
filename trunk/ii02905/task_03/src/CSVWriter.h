
#pragma once

#include "Simulation.h"

#include <string>

class CSVWriter
{
public:
    static void save(
        const std::string& filename,
        const std::vector<SimulationResult>& results
    );
};
