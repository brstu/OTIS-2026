#pragma once

/**
 * @file Simulation.h
 * @brief Simulation engine supporting Mode A (fixed steps) and Mode B (until error).
 */

#include "models.h"
#include "PIDController.h"
#include <vector>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>

 /**
  * @struct SimRow
  * @brief One row of simulation output.
  */
struct SimRow {
    int tau;
    double setpoint;
    double y;
    double error;
    double u;
};

/**
 * @class Simulation
 * @brief Runs closed-loop simulation with PID controller.
 */
class Simulation {
public:
    /**
     * @brief Mode A: fixed number of steps.
     */
    static std::vector<SimRow> runFixed(Plant& plant, PIDController& pid,
        double setpoint, int steps,
        double initialY = 0.0) {
        std::vector<SimRow> rows;
        plant.reset();
        pid.reset();

        double y = initialY;
        for (int tau = 1; tau <= steps; ++tau) {
            const double u = pid.compute(setpoint, y);
            y = plant.step(u);
            const double e = setpoint - y;
            rows.push_back({ tau, setpoint, y, e, u });
        }
        return rows;
    }

    /**
     * @brief Mode B: run until |error| <= eps.
     */
    static std::vector<SimRow> runUntilError(Plant& plant, PIDController& pid,
        double setpoint, double eps,
        int maxSteps = 10000,
        double initialY = 0.0) {
        std::vector<SimRow> rows;
        plant.reset();
        pid.reset();

        double y = initialY;
        for (int tau = 1; tau <= maxSteps; ++tau) {
            const double u = pid.compute(setpoint, y);
            y = plant.step(u);
            const double e = setpoint - y;
            rows.push_back({ tau, setpoint, y, e, u });
            if (std::fabs(e) <= eps) break;
        }
        return rows;
    }

    /**
     * @brief Save simulation rows to CSV.
     */
    static void saveCsv(const std::string& path, const std::vector<SimRow>& rows) {
        std::ofstream out(path);
        if (!out) return;
        out << "tau,setpoint,y,error,u\n";
        for (const auto& r : rows) {
            out << r.tau << "," << r.setpoint << "," << r.y << ","
                << r.error << "," << r.u << "\n";
        }
    }

    /**
     * @brief Print table to console.
     */
    static void printTable(const std::vector<SimRow>& rows) {
        std::cout << std::setw(6) << "tau"
            << std::setw(12) << "setpoint"
            << std::setw(12) << "y"
            << std::setw(12) << "error"
            << std::setw(12) << "u" << "\n";
        for (const auto& r : rows) {
            std::cout << std::setw(6) << r.tau
                << std::setw(12) << std::fixed << std::setprecision(4) << r.setpoint
                << std::setw(12) << std::fixed << std::setprecision(4) << r.y
                << std::setw(12) << std::fixed << std::setprecision(4) << r.error
                << std::setw(12) << std::fixed << std::setprecision(4) << r.u
                << "\n";
        }
    }
};