#include "CsvExport.h"

#include <fstream>
#include <iomanip>
#include <ostream>

bool writeCsv(const std::string& filename, const LoopResult& result) {
    std::ofstream file(filename);
    if (!file.is_open()) {
        return false;
    }

    file << "step,time,setpoint,output,control,error\n";
    file << std::fixed << std::setprecision(6);

    for (std::size_t k = 0; k < result.size(); ++k) {
        file << k << ','
             << result.time[k] << ','
             << result.setpoint[k] << ','
             << result.output[k] << ','
             << result.control[k] << ','
             << result.error[k] << '\n';
    }

    return file.good();
}

void printTable(std::ostream& out, const LoopResult& result, std::size_t maxRows) {
    out << std::setw(7) << "step"
        << std::setw(10) << "time"
        << std::setw(12) << "setpoint"
        << std::setw(12) << "output"
        << std::setw(12) << "control"
        << std::setw(12) << "error" << '\n';

    out << std::fixed << std::setprecision(4);

    const std::size_t rows = result.size() < maxRows ? result.size() : maxRows;
    for (std::size_t k = 0; k < rows; ++k) {
        out << std::setw(7) << k
            << std::setw(10) << result.time[k]
            << std::setw(12) << result.setpoint[k]
            << std::setw(12) << result.output[k]
            << std::setw(12) << result.control[k]
            << std::setw(12) << result.error[k] << '\n';
    }

    if (rows < result.size()) {
        out << "... " << (result.size() - rows) << " more rows (see results.csv)\n";
    }
}
