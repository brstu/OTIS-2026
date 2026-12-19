#include "Simulation.h"
#include <cmath>
#include <iomanip>
#include <ostream>
#include <stdexcept>

namespace otis14 {
Signal selectSignal(int type) {
    switch (type) {
    case 1: return [](int) { return 1.0; };
    case 2: return [](int k) { return k == 0 ? 1.0 : 0.0; };
    case 3: return [](int k) { return std::sin(k); };
    default: throw std::invalid_argument("Choose signal 1, 2 or 3");
    }
}

void writeCsv(std::ostream& out, const Series& data) {
    out << "k,u(k),y(k+1)\n" << std::setprecision(15);
    for (std::size_t k = 0; k < data.size(); ++k) {
        out << k << ',' << data[k].input << ',' << data[k].output << '\n';
    }
}
}
