/**
 * @file ClosedLoop.cpp
 * @brief Реализация замкнутого контура, вывода таблицы и экспорта в CSV.
 */
#include "ClosedLoop.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <fstream>
#include <iomanip>
#include <ios>
#include <ostream>
#include <sstream>
#include <stdexcept>

namespace {

constexpr int kTableIndexWidth = 5;     ///< Ширина колонки t.
constexpr int kTableValueWidth = 12;    ///< Ширина числовых колонок.
constexpr int kTablePrecision = 4;      ///< Знаков после запятой в таблице.
constexpr int kCsvPrecision = 6;        ///< Знаков после запятой в CSV.
constexpr std::size_t kReserveLimit = 4096;  ///< Предел предварительного резерва строк.

/** @brief Проверяет параметры симуляции, при ошибке бросает исключение. */
void validate(const SimParams& p) {
    if (!std::isfinite(p.setpoint) || !std::isfinite(p.initialOutput)) {
        throw std::invalid_argument("runClosedLoop: setpoint and initialOutput must be finite");
    }
    if (p.mode == SimMode::FixedSteps) {
        if (p.steps < 1) {
            throw std::invalid_argument("runClosedLoop: steps must be >= 1");
        }
    } else {
        if (!(p.eps > 0.0) || !std::isfinite(p.eps)) {
            throw std::invalid_argument("runClosedLoop: eps must be positive and finite");
        }
        if (p.maxSteps < 1) {
            throw std::invalid_argument("runClosedLoop: maxSteps must be >= 1");
        }
    }
}

}  // namespace

SimResult runClosedLoop(Model& plant, PidController& pid, const SimParams& params) {
    validate(params);

    plant.reset();
    pid.reset();

    const bool untilSettled = (params.mode == SimMode::UntilSettled);
    const int limit = untilSettled ? params.maxSteps : params.steps;

    SimResult result;
    result.rows.reserve(std::min(static_cast<std::size_t>(limit), kReserveLimit));

    double y = params.initialOutput;
    for (int t = 0; t < limit; ++t) {
        const double e = params.setpoint - y;
        const double u = pid.step(params.setpoint, y);
        y = plant.next(u);
        result.rows.push_back(SimRow{t, params.setpoint, e, u, y});

        if (!std::isfinite(y)) {
            result.diverged = true;
            break;
        }
        if (untilSettled && std::fabs(e) < params.eps) {
            result.reached = true;
            return result;
        }
    }
    return result;
}

void printTable(std::ostream& out, const std::vector<SimRow>& rows) {
    const std::ios_base::fmtflags savedFlags = out.flags();
    const std::streamsize savedPrecision = out.precision();

    out << std::setw(kTableIndexWidth) << "t"
        << std::setw(kTableValueWidth) << "w"
        << std::setw(kTableValueWidth) << "e(t)"
        << std::setw(kTableValueWidth) << "u(t)"
        << std::setw(kTableValueWidth) << "y(t)" << '\n';
    out << std::string(kTableIndexWidth + 4 * kTableValueWidth, '-') << '\n';

    out << std::fixed << std::setprecision(kTablePrecision);
    for (const SimRow& r : rows) {
        out << std::setw(kTableIndexWidth) << r.t
            << std::setw(kTableValueWidth) << r.w
            << std::setw(kTableValueWidth) << r.e
            << std::setw(kTableValueWidth) << r.u
            << std::setw(kTableValueWidth) << r.y << '\n';
    }

    out.flags(savedFlags);
    out.precision(savedPrecision);
}

bool saveCsv(const std::string& path, const std::vector<SimRow>& rows) {
    std::ofstream file(path);
    if (!file.is_open()) {
        return false;
    }
    file << "t;w;e;u;y\n";
    file << std::fixed << std::setprecision(kCsvPrecision);
    for (const SimRow& r : rows) {
        file << r.t << ';' << r.w << ';' << r.e << ';' << r.u << ';' << r.y << '\n';
    }
    file.flush(); file.close();
    return file.good();
}

std::string describeResult(const SimParams& params, const SimResult& result) {
    std::ostringstream text;
    if (result.diverged) {
        text << "WARNING: plant output is not finite - simulation stopped at step "
             << (result.rows.empty() ? 0 : result.rows.back().t) << ".";
    } else if (params.mode == SimMode::FixedSteps) {
        text << "Mode A finished: " << result.rows.size() << " steps.";
    } else if (result.reached) {
        text << "Steady state reached: |e| < eps after " << result.rows.size() << " steps.";
    } else {
        text << "WARNING: |e| >= eps within the step limit (" << params.maxSteps << ").";
    }
    return text.str();
}
