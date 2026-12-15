/**
 * @file simulation.cpp
 * @brief Реализация моделирования замкнутого контура.
 */
#include "simulation.hpp"
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>

SimulationResult Simulation::run(
    const Model& model,
    PIDController& controller,
    const SimulationSettings& settings) {

    SimulationResult result{nullptr, 0, false};
    if (settings.maxSteps <= 0 || settings.dt <= 0.0) return result;

    result.rows = new SimulationRow[settings.maxSteps];

    double y = settings.initialY;
    double yPrev = settings.initialY;
    double yPrev2 = settings.initialY;

    for (int k = 0; k < settings.maxSteps; ++k) {
        const double u = controller.update(settings.setpoint, y);
        const double nextY = model.calculateNext(y, yPrev, yPrev2, u, settings.dt);

        if (!std::isfinite(nextY)) break;

        const double error = settings.setpoint - nextY;
        result.rows[result.count++] = {
            k + 1,
            (k + 1) * settings.dt,
            settings.setpoint,
            u,
            nextY,
            error
        };

        yPrev2 = yPrev;
        yPrev = y;
        y = nextY;

        if (settings.stopMode == StopMode::ByTolerance &&
            std::abs(error) <= settings.tolerance) {
            result.reachedTolerance = true;
            break;
        }
    }

    return result;
}

void Simulation::release(SimulationResult& result) {
    delete[] result.rows;
    result.rows = nullptr;
    result.count = 0;
    result.reachedTolerance = false;
}

bool Simulation::saveCsv(const SimulationResult& result, const std::string& path) {
    std::ofstream file(path);
    if (!file) return false;

    file << "step,time,setpoint,input,output,error\n";
    file << std::fixed << std::setprecision(8);
    for (int i = 0; i < result.count; ++i) {
        const auto& r = result.rows[i];
        file << r.step << ',' << r.time << ',' << r.setpoint << ','
             << r.input << ',' << r.output << ',' << r.error << '\n';
    }
    return true;
}

void Simulation::printTable(const SimulationResult& result) {
    std::cout << "\n"
              << std::setw(6) << "Шаг"
              << std::setw(12) << "Время"
              << std::setw(14) << "Задание"
              << std::setw(14) << "Вход u"
              << std::setw(14) << "Выход y"
              << std::setw(14) << "Ошибка" << '\n';

    std::cout << std::fixed << std::setprecision(5);
    for (int i = 0; i < result.count; ++i) {
        const auto& r = result.rows[i];
        std::cout << std::setw(6) << r.step
                  << std::setw(12) << r.time
                  << std::setw(14) << r.setpoint
                  << std::setw(14) << r.input
                  << std::setw(14) << r.output
                  << std::setw(14) << r.error << '\n';
    }
}
