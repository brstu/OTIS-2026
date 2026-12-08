
#include "CSVWriter.h"

#include <fstream>
#include <iomanip>
#include <locale>
#include <stdexcept>

void CSVWriter::save(
    const std::string& filename,
    const std::vector<SimulationResult>& results)
{
    std::ofstream file(filename);

    if (!file.is_open())
    {
        throw std::runtime_error("Cannot create CSV file");
    }

    // Используем точку в качестве десятичного разделителя.
    file.imbue(std::locale::classic());

    file << "Step,Time,Setpoint,Output,Error,Control\n";

    file << std::fixed << std::setprecision(6);

    for (const SimulationResult& result : results)
    {
        file << result.step << ','
             << result.time << ','
             << result.setpoint << ','
             << result.output << ','
             << result.error << ','
             << result.control << '\n';
    }

    file.close();
}
