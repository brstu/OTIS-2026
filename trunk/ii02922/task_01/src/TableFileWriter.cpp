#include "TableFileWriter.h"

#include <fstream>
#include <iomanip>

#include "OutputPathSanitizer.h"
#include "SimulationError.h"

void TableFileWriter::write(const std::string& path,
                            const SimulationTable& table) {
    const std::string safePath = OutputPathSanitizer::sanitize(path);
    std::ofstream out(safePath);
    if (!out) {
        throw SimulationError("Не удалось открыть файл для записи: " +
                              safePath);
    }
    out << "tau\tu\ty\n";
    out << std::fixed << std::setprecision(6);
    for (const Sample& sample : table.samples()) {
        out << sample.tau << '\t' << sample.u << '\t' << sample.y << '\n';
    }
}
