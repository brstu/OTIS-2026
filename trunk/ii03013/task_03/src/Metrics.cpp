#include "Metrics.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

StepMetrics computeMetrics(const LoopResult& result, double bandPercent) {
    if (result.size() == 0) {
        throw std::invalid_argument("Result must not be empty.");
    }
    if (!(bandPercent > 0.0)) {
        throw std::invalid_argument("Tolerance band must be positive.");
    }

    const double w = result.setpoint.front();
    if (w == 0.0) {
        throw std::invalid_argument("Setpoint must not be zero for percentage metrics.");
    }

    const double sign = w > 0.0 ? 1.0 : -1.0;
    const double target = std::fabs(w);
    const double band = bandPercent / 100.0 * target;
    const double nan = std::numeric_limits<double>::quiet_NaN();

    StepMetrics m;
    m.riseTime = nan;
    m.settlingTime = nan;

    double peak = sign * result.output.front();
    std::size_t lastOutside = 0;
    bool anyOutside = false;

    for (std::size_t k = 0; k < result.size(); ++k) {
        const double scaled = sign * result.output[k];
        peak = std::max(peak, scaled);

        if (std::isnan(m.riseTime) && scaled >= 0.9 * target) {
            m.riseTime = result.time[k];
        }
        if (std::fabs(scaled - target) > band) {
            lastOutside = k;
            anyOutside = true;
        }
    }

    m.overshootPercent = std::max(0.0, (peak - target) / target * 100.0);
    m.steadyStateError = std::fabs(w - result.output.back());

    if (!anyOutside) {
        m.settlingTime = result.time.front();
    } else if (lastOutside + 1 < result.size()) {
        m.settlingTime = result.time[lastOutside + 1];
    }
    return m;
}
