#pragma once
#include "Models.h"
#include <cmath>
#include <cstddef>
#include <iosfwd>
#include <stdexcept>
#include <vector>

namespace otis14 {
using Signal = double (*)(int);
Signal selectSignal(int type);

struct Sample {
    double input;
    double output;
};
using Series = std::vector<Sample>;

template<class InputSignal>
Series simulate(Model& model, int count, const InputSignal& signal) {
    if (count < 1 || count > 100000) {
        throw std::invalid_argument("Use 1 to 100000 steps");
    }
    model.resetState();
    Series data;
    data.reserve(static_cast<std::size_t>(count));
    for (int k = 0; k < count; ++k) {
        const double u = signal(k);
        const double next = model.computeStep(u);
        if (!std::isfinite(next)) {
            throw std::overflow_error("Non-finite output. Reduce the number of steps or check coefficients.");
        }
        data.push_back({u, next});
    }
    return data;
}

void writeCsv(std::ostream& out, const Series& data);
void writeChart(std::ostream& out, const Series& data, const char* model, int signal);
}
