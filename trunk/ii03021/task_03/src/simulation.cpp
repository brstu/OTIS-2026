#include "simulation.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>

namespace pidlab {

SimResult runSimulation(Plant& plant, PidController& pid, const SimConfig& cfg) {
    SimResult result;
    plant.reset(cfg.y0);
    pid.reset();

    std::size_t inBand = 0;
    for (std::size_t k = 0;; ++k) {
        if (cfg.mode == SimMode::FixedSteps && k >= cfg.steps) break;
        if (cfg.mode == SimMode::UntilSettled && k >= cfg.maxSteps) break;

        const double y = plant.output();
        const double e = cfg.setpoint - y;
        const double u = pid.compute(e);
        result.rows.push_back({k, static_cast<double>(k) * cfg.dt, cfg.setpoint, y, e, u});

        if (cfg.mode == SimMode::UntilSettled) {
            inBand = (std::fabs(e) <= cfg.epsilon) ? inBand + 1 : 0;
            if (inBand >= cfg.holdSteps) {
                result.settled = true;
                break;
            }
        }
        plant.step(u);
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
    std::string out;
    char buf[160];
    std::snprintf(buf, sizeof buf, "%6s | %9s | %10s | %10s | %10s | %10s\n", "k", "t, s", "w", "y",
                  "e", "u");
    out += buf;
    out += "-------+-----------+------------+------------+------------+-----------\n";
    for (std::size_t i = 0; i < result.rows.size(); ++i) {
        if (i % step != 0 && i + 1 != result.rows.size()) continue;
        const auto& r = result.rows[i];
        std::snprintf(buf, sizeof buf, "%6zu | %9.3f | %10.4f | %10.4f | %10.4f | %10.4f\n", r.k, r.t,
                      r.w, r.y, r.e, r.u);
        out += buf;
    }
    return out;
}

bool writeCsv(const SimResult& result, const std::string& path) {
    std::ofstream f(path);
    if (!f) return false;
    f << "k,t,w,y,e,u\n";
    char buf[160];
    for (const auto& r : result.rows) {
        std::snprintf(buf, sizeof buf, "%zu,%.6f,%.6f,%.6f,%.6f,%.6f\n", r.k, r.t, r.w, r.y, r.e, r.u);
        f << buf;
    }
    return static_cast<bool>(f);
}

}  // namespace pidlab
