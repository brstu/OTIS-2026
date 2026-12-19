#include "simulation.hpp"

#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>

SimulationResult Simulation::run(
    const Model& model,
    PIDController& controller,
    const SimulationSettings& settings) {

    SimulationResult result{{}, false};

    if (settings.maxSteps <= 0 || settings.dt <= 0.0) {
        return result;
    }

    result.rows.reserve(static_cast<std::size_t>(settings.maxSteps));

    double y = settings.initialY;
    double yPrev = settings.initialY;
    double yPrev2 = settings.initialY;
    bool stopRequested = false;

    for (int k = 0; k < settings.maxSteps && !stopRequested; ++k) {
        const double u = controller.update(settings.setpoint, y);
        const double nextY = model.calculateNext(
            y, yPrev, yPrev2, u, settings.dt);

        if (!std::isfinite(nextY)) {
            stopRequested = true;
        } else {
            const double error = settings.setpoint - nextY;

            result.rows.push_back({
                k + 1,
                (k + 1) * settings.dt,
                settings.setpoint,
                u,
                nextY,
                error
            });

            yPrev2 = yPrev;
            yPrev = y;
            y = nextY;

            if (settings.stopMode == StopMode::ByTolerance &&
                std::abs(error) <= settings.tolerance) {
                result.reachedTolerance = true;
                stopRequested = true;
            }
        }
    }

    return result;
}

void Simulation::release(SimulationResult& result) {
    result.rows.clear();
    result.reachedTolerance = false;
}

bool Simulation::saveCsv(
    const SimulationResult& result,
    const std::string& path) {

    std::ofstream file(path);

    if (!file) {
        return false;
    }

    file << "step,time,setpoint,input,output,error\n";
    file << std::fixed << std::setprecision(8);

    for (const auto& r : result.rows) {
        file << r.step << ','
             << r.time << ','
             << r.setpoint << ','
             << r.input << ','
             << r.output << ','
             << r.error << '\n';
    }

    return true;
}

void Simulation::printTable(const SimulationResult& result) {
    const char* line =
        "+------+------------+--------------+--------------+--------------+--------------+";

    std::cout << "\n";
    std::cout << "                  РЕЗУЛЬТАТЫ МОДЕЛИРОВАНИЯ\n";
    std::cout << line << '\n';

    std::cout
        << "| Шаг  | Время      | Задание      | Вход u       | Выход y      | Ошибка       |\n";

    std::cout << line << '\n';

    std::cout << std::scientific << std::setprecision(5);

    for (const auto& r : result.rows) {
        std::cout << "|"
                  << std::right
                  << std::setw(6) << r.step << "|"
                  << std::setw(12) << r.time << "|"
                  << std::setw(14) << r.setpoint << "|"
                  << std::setw(14) << r.input << "|"
                  << std::setw(14) << r.output << "|"
                  << std::setw(14) << r.error << "|\n";
    }

    std::cout << line << '\n';
    std::cout << "Всего рассчитано шагов: " << result.rows.size() << '\n';

    std::cout << std::defaultfloat;
}
