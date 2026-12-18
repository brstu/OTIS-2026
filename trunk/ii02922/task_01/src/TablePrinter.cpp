#include "TablePrinter.h"

#include <iomanip>
#include <ostream>

void TablePrinter::print(std::ostream& os, const SimulationTable& table) {
    os << std::fixed << std::setprecision(4);
    os << "+------+--------------+--------------+\n";
    os << "| tau  |      u(tau)  |      y(tau)  |\n";
    os << "+------+--------------+--------------+\n";
    for (const Sample& sample : table.samples()) {
        os << "| " << std::setw(4) << sample.tau << " | " << std::setw(12)
           << sample.u << " | " << std::setw(12) << sample.y << " |\n";
    }
    os << "+------+--------------+--------------+\n";
}
