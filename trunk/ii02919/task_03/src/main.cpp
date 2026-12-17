/**
 * @file main.cpp
 * @brief Точка входа: выбор объекта, режима, запуск симуляции, вывод CSV и графиков.
 */
#include "Plant.h"
#include "PIDController.h"
#include "Simulation.h"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <memory>
#include <string>

int main() {
    const double dt = 0.1;
    const double setpoint = 100.0;
    const double Kp = 2.0;
    const double Ki = 0.5;
    const double Kd = 0.1;
    const double uMin = -100.0;
    const double uMax = 100.0;

    int plantChoice = 1;
    int mode = 0;
    int n = 200;
    double eps = 0.1;

    std::cout << "Выберите объект: 1-Linear(1.7), 2-Nonlinear(2.1), 3-ODE(3.5): ";
    std::cin >> plantChoice;
    std::cout << "Режим: 0-по шагам (A), 1-до |e|<eps (B): ";
    std::cin >> mode;
    if (mode == 0) { std::cout << "n = "; std::cin >> n; }
    else { std::cout << "eps = "; std::cin >> eps; }

    std::unique_ptr<Plant> plant;
    if (plantChoice == 1) plant = std::make_unique<LinearPlant>();
    else if (plantChoice == 2) plant = std::make_unique<NonlinearPlant>();
    else plant = std::make_unique<ODEPlant>(dt);

    PIDController pid(Kp, Ki, Kd, dt, uMin, uMax);
    const SimulationOptions options{mode, n, eps};
    auto data = runSimulation(*plant, pid, setpoint, dt, options);

    // Табличный вывод
    std::cout << "\n step | time | setpoint | output | control | error\n";
    std::cout << "------+------+----------+--------+---------+-------\n";
    for (const auto& s : data) {
        std::cout << std::setw(5) << s.step << " | "
                  << std::fixed << std::setprecision(2) << s.time << " | "
                  << s.setpoint << " | " << s.output << " | "
                  << s.control << " | " << s.error << "\n";
    }

    // CSV
    std::ofstream csv("result.csv");
    csv << "step,time,setpoint,output,control,error\n";
    for (const auto& s : data) {
        csv << s.step << "," << s.time << "," << s.setpoint << ","
            << s.output << "," << s.control << "," << s.error << "\n";
    }
    csv.close();

    std::cout << "\nCSV сохранён: result.csv\n";
    std::cout << "Запуск графика: python3 plot_results.py\n";
    std::system("python3 plot_results.py");
    return 0;
}
