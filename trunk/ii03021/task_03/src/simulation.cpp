#include "simulation.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <sstream>

#include "path_utils.hpp"

namespace pidlab {

SimResult runSimulation(Plant& plant, PidController& pid, const SimConfig& cfg) {
    SimResult result;
    plant.reset(cfg.y0);
    pid.reset();

    const std::size_t stepLimit = (cfg.mode == SimMode::FixedSteps) ? cfg.steps : cfg.maxSteps;
    std::size_t inBand = 0;

    for (std::size_t k = 0; k < stepLimit && !result.settled; ++k) {
        const double y = plant.output();
        const double e = cfg.setpoint - y;
        const double u = pid.compute(e);
        result.rows.push_back({k, static_cast<double>(k) * cfg.dt, cfg.setpoint, y, e, u});

        if (cfg.mode == SimMode::UntilSettled) {
            inBand = (std::fabs(e) <= cfg.epsilon) ? inBand + 1 : 0;
            if (inBand >= cfg.holdSteps) {
                result.settled = true;
            }
        }
        if (!result.settled) {
            plant.step(u);
        }
    }
    return result;
}

Metrics computeMetrics(const SimResult& result, double setpoint) {
    Metrics m;
    if (result.rows.empty()) return m;

    double ymax = result.rows.front().y;
    for (const auto& r : result.rows) {
        ymax = std::max(ymax, r.y);
        m.maxControl = std::max(m.maxControl, r.u);
    }
    if (setpoint != 0.0) {
        m.overshootPercent = std::max(0.0, (ymax - setpoint) / std::fabs(setpoint) * 100.0);
    }
    m.steadyStateError = std::fabs(result.rows.back().e);

    // Время установления: после последнего выхода за зону ±2 % от setpoint.
    const double band = 0.02 * std::fabs(setpoint);
    m.settlingTime = -1.0;
    for (std::size_t i = result.rows.size(); i-- > 0;) {
        if (std::fabs(result.rows[i].e) > band) {
            if (i + 1 < result.rows.size()) m.settlingTime = result.rows[i + 1].t;
            break;
        }
        if (i == 0) m.settlingTime = result.rows[0].t;
    }
    return m;
}

std::string formatTable(const SimResult& result, std::size_t step) {
    if (step < 1) step = 1;
    std::ostringstream out;
    out << std::setw(6) << "k" << " | "
        << std::setw(9) << "t, s" << " | "
        << std::setw(10) << "w" << " | "
        << std::setw(10) << "y" << " | "
        << std::setw(10) << "e" << " | "
        << std::setw(10) << "u" << "\n"
        << "-------+-----------+------------+------------+------------+-----------\n";
    out << std::fixed;
    for (std::size_t i = 0; i < result.rows.size(); ++i) {
        if (i % step != 0 && i + 1 != result.rows.size()) continue;
        const auto& r = result.rows[i];
        out << std::setw(6) << r.k << " | "
            << std::setw(9) << std::setprecision(3) << r.t << " | "
            << std::setw(10) << std::setprecision(4) << r.w << " | "
            << std::setw(10) << std::setprecision(4) << r.y << " | "
            << std::setw(10) << std::setprecision(4) << r.e << " | "
            << std::setw(10) << std::setprecision(4) << r.u << "\n";
    }
    return out.str();
}

bool writeCsv(const SimResult& result, const std::string& path) {
    const auto safePath = resolveSafeOutputPath(path);
    if (!safePath) return false;

    std::ofstream f(*safePath);
    if (!f) return false;
    f << "k,t,w,y,e,u\n" << std::fixed << std::setprecision(6);
    for (const auto& r : result.rows) {
        f << r.k << ',' << r.t << ',' << r.w << ',' << r.y << ',' << r.e << ',' << r.u << '\n';
    }
    return static_cast<bool>(f);
}

}  // namespace pidlab
