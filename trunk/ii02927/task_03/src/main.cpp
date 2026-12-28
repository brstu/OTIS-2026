/**
 * @file main.cpp
 * @brief Entry point for Lab 3: PID controller simulation with auto-plot.
 */

#include <iostream>
#include <memory>
#include <string>
#include <cstdlib>
#include <limits>
#include "models.h"
#include "PIDController.h"
#include "Simulation.h"

static int readInt(const std::string& prompt, int minValue) {
    int v = 0;
    while (true) {
        std::cout << prompt;
        if (std::cin >> v && v >= minValue) return v;
        std::cout << "  Invalid input. Try again.\n";
        std::cin.clear();
        std::cin.ignore(10000, '\n');
    }
}

static double readDouble(const std::string& prompt) {
    double v = 0.0;
    while (true) {
        std::cout << prompt;
        if (std::cin >> v) return v;
        std::cout << "  Invalid input. Try again.\n";
        std::cin.clear();
        std::cin.ignore(10000, '\n');
    }
}

int main() {
    std::cout << " OTIS-2026 | Lab #3 | Variant 27 (ii02927)\n\n";

    std::cout << "Select plant:\n"
        << "  1) Linear (Model 1.6)\n"
        << "  2) Nonlinear (Model 2.8)\n"
        << "  3) Differential (Model 3.10)\n";
    const int plantChoice = readInt("Your choice (1-3): ", 1);

    std::unique_ptr<Plant> plant;
    if (plantChoice == 1) {
        const double p1 = readDouble("  p1 = ");
        const double p2 = readDouble("  p2 = ");
        const double p3 = readDouble("  p3 = ");
        const double gain = readDouble("  gain = ");
        plant = std::make_unique<PlantLinear>(p1, p2, p3, gain);
    }
    else if (plantChoice == 2) {
        const double a = readDouble("  alpha = ");
        const double b = readDouble("  beta = ");
        const double c = readDouble("  gamma = ");
        plant = std::make_unique<PlantNonlinear>(a, b, c);
    }
    else {
        const double d = readDouble("  decay = ");
        const double o = readDouble("  offset = ");
        const double dt = readDouble("  dt = ");
        plant = std::make_unique<PlantDiff>(d, o, dt);
    }

    std::cout << "\nPID coefficients:\n";
    const double kp = readDouble("  Kp = ");
    const double ki = readDouble("  Ki = ");
    const double kd = readDouble("  Kd = ");
    const double dt = readDouble("  dt = ");

    PIDController pid(kp, ki, kd, dt, -100.0, 100.0);

    const double setpoint = readDouble("\nSetpoint (temperature): ");

    std::cout << "\nSelect simulation mode:\n"
        << "  1) Mode A: fixed number of steps\n"
        << "  2) Mode B: until |error| <= eps\n";
    const int mode = readInt("Your choice (1-2): ", 1);

    std::vector<SimRow> rows;
    if (mode == 1) {
        const int steps = readInt("Number of steps n: ", 1);
        rows = Simulation::runFixed(*plant, pid, setpoint, steps);
    }
    else {
        const double eps = readDouble("Tolerance epsilon: ");
        rows = Simulation::runUntilError(*plant, pid, setpoint, eps);
    }

    Simulation::printTable(rows);
    Simulation::saveCsv("result_task3.csv", rows);

    std::cout << "\nSaved to result_task3.csv\n";

    // »щем plot_pid.py на два уровн€ выше (из build/Debug в корень task_03)
    std::cout << "Generating plot with Python...\n";
    const std::string cmd = "python ..\\..\\plot_pid.py result_task3.csv"; // NOSONAR
    if (std::system(cmd.c_str()) == 0) {
        std::cout << "[OK] Plot generated\n";
    }
    else {
        std::cout << "[WARNING] Python failed. Ensure pandas and matplotlib are installed.\n";
    }

    std::cout << "Done.\n";
    std::system("pause"); // NOSONAR
    return 0;
}