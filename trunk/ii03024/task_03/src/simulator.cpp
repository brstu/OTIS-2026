/**
 * @file simulator.cpp
 * @brief Реализация режимов симуляции замкнутой САУ и экспорта в CSV.
 * @author Стельмашук А. К. (ii03024)
 * @date 2026
 */

#include "simulator.h"
#include <cmath>
#include <fstream>
#include <iomanip>

std::vector<SimulationStep> Simulator::runFixedSteps(
    Model& model,
    PIDController& pid,
    double setpoint,
    int steps,
    double dt,
    double y0
) {
    std::vector<SimulationStep> history;
    if (steps < 0) return history;

    history.reserve(static_cast<size_t>(steps) + 1);
    model.reset(y0);
    pid.reset();

    for (int tau = 0; tau <= steps; ++tau) {
        double y_curr = model.getOutput();
        double err = setpoint - y_curr;
        double u = pid.compute(setpoint, y_curr);

        history.push_back({tau, tau * dt, setpoint, y_curr, err, u});

        if (tau < steps) {
            model.nextStep(u, dt);
        }
    }
    return history;
}

std::vector<SimulationStep> Simulator::runUntilSteadyState(
    Model& model,
    PIDController& pid,
    double setpoint,
    double epsilon,
    double dt,
    int settle_window,
    int max_steps,
    double y0
) {
    std::vector<SimulationStep> history;
    model.reset(y0);
    pid.reset();

    int in_band_count = 0;

    for (int tau = 0; tau <= max_steps; ++tau) {
        double y_curr = model.getOutput();
        double err = setpoint - y_curr;
        double u = pid.compute(setpoint, y_curr);

        history.push_back({tau, tau * dt, setpoint, y_curr, err, u});

        if (std::abs(err) <= epsilon) {
            in_band_count++;
            if (in_band_count >= settle_window) {
                break;
            }
        } else {
            in_band_count = 0;
        }

        model.nextStep(u, dt);
    }
    return history;
}

bool Simulator::exportToCSV(const std::string& filename, const std::vector<SimulationStep>& data) {
    std::ofstream fout(filename);
    if (!fout.is_open()) {
        return false;
    }

    fout << "tau,time,setpoint,y,error,u\n";
    fout << std::fixed << std::setprecision(6);
    for (const auto& row : data) {
        fout << row.step << ","
             << row.time << ","
             << row.setpoint << ","
             << row.output << ","
             << row.error << ","
             << row.control << "\n";
    }
    fout.close();
    return true;
}
