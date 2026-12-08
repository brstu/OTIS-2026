
#include "CSVWriter.h"

#include <fstream>
#include <iomanip>
#include <locale>

void CSVWriter::save(
    const std::string& filename,
    const std::vector<SimulationResult>& results
) {
    std::ofstream file(filename);

    if (!file.is_open()) {
        throw CsvWriteException("Cannot create CSV file: " + filename);
    }

    file.imbue(std::locale::classic());

    file << "Step,Time,Setpoint,Output,Error,Control\n";
    file << std::fixed << std::setprecision(6);

    for (const SimulationResult& result : results) {
        file << result.step << ','
             << result.time << ','
             << result.setpoint << ','
             << result.output << ','
             << result.error << ','
             << result.control << '\n';
    }

    if (!file) {
        throw CsvWriteException("Error while writing CSV file: " + filename);
    }
}
