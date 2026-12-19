/**
 * @file main.cpp
 * @brief Главная точка входа. Настройка САУ, симуляция и запуск визуализации.
 */

#include <iostream>
#include <iomanip>
#include <fstream>
#include <memory>
#include <string>
#include <limits>
#include <cmath>
#include "Models.h"
#include "PidController.h"

 
static double readDouble(const std::string& prompt) {
    double value = 0.0;
    while (true) {
        std::cout << prompt;
        if (std::cin >> value) {
            return value;
        }
        std::cout << "Please enter a valid floating-point number\n";
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
}

static double readPositiveDouble(const std::string& prompt) {
    while (true) {
        if (const double value = readDouble(prompt); value > 0.0) {
            return value;
        }
        std::cout << "[ERROR] Value must be strictly positive (> 0)!\n";
    }
}

static int readIntRange(const std::string& prompt, int minVal, int maxVal) {
    int value = 0;
    while (true) {
        std::cout << prompt;
        if (std::cin >> value && value >= minVal && value <= maxVal) {
            return value;
        }
        std::cout << "Enter an integer between "
            << minVal << " and " << maxVal << "\n";
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
}

static std::unique_ptr<model_standard> selectAndCreatePlant(double dt) {
    std::cout << "\nSelect plant model to simulate:\n";
    std::cout << "  1. Model 1.7\n";
    std::cout << "  2. Model 2.9\n";
    std::cout << "  3. Model 3.1\n";

    const int choice = readIntRange("Enter choice [1-3]: ", 1, 3);

    if (choice == 1) {
        std::cout << "\nEnter parameters for Linear Model 1.7:\n";
        const double a = readDouble("  Enter coefficient a (recommended 0.5): ");
        const double b1 = readDouble("  Enter coefficient b1 (recommended 0.4): ");
        const double b2 = readDouble("  Enter coefficient b2 (recommended 0.2): ");
        const double b3 = readDouble("  Enter coefficient b3 (recommended 0.1): ");
        return std::make_unique<Model1_7>(a, b1, b2, b3);
    }
    if (choice == 2) {
        std::cout << "\nEnter parameters for Non-Linear Model 2.9:\n";
        const double a = readDouble("  Enter coefficient a (recommended 0.6): ");
        const double b = readDouble("  Enter coefficient b (recommended 0.8): ");
        return std::make_unique<Model2_9>(a, b);
    }

    // choice == 3
    std::cout << "\nEnter parameters for Differential Model 3.1:\n";
    const double a = readDouble("  Enter coefficient a (recommended 0.5): ");
    const double b = readDouble("  Enter coefficient b (recommended 1.0): ");
    return std::make_unique<Model3_1>(a, dt, b);
}

int main() {
    std::cout << "============================================================\n";
    std::cout << "PID Control system simulation\n";
    std::cout << "============================================================\n";

    const double dt = readPositiveDouble("Enter sampling period dt [s] (e.g., 0.1): ");

    std::cout << "\nEnter PID controller parameters:\n";
    const double Kp = readDouble("  Enter proportional gain Kp (e.g., 1.2): ");
    const double Ki = readDouble("  Enter integral gain Ki     (e.g., 0.35): ");
    const double Kd = readDouble("  Enter derivative gain Kd   (e.g., 0.08): ");

    double uMin = 0.0;
    double uMax = 0.0;
    while (true) {
        uMin = readDouble("  Enter minimum actuator limit u_min (e.g., -100): ");
        uMax = readDouble("  Enter maximum actuator limit u_max (e.g.,  100): ");
        if (uMin < uMax) {
            break;
        }
        std::cout << "u_min must be strictly less than u_max\n";
    }

    PidController pid(Kp, Ki, Kd, dt, uMin, uMax);

    std::unique_ptr<model_standard> plant = selectAndCreatePlant(dt);

    std::cout << "\nSelect simulation termination mode:\n";
    std::cout << "  1. Mode A: Fixed number of time steps (N)\n";
    std::cout << "  2. Mode B: Run until convergence (|e| <= epsilon or max steps)\n";
    const int mode = readIntRange("Enter choice [1-2]: ", 1, 2);

    const double targetW = readDouble("\nEnter setpoint / target value w (e.g., 10.0): ");

    int maxSteps = 100;
    double epsilon = 0.01;
    if (mode == 1) {
        maxSteps = readIntRange("Enter total number of steps N [1-10000]: ", 1, 10000);
    }
    else {
        epsilon = readPositiveDouble("Enter error tolerance epsilon (e.g., 0.01): ");
        maxSteps = readIntRange("Enter safety max steps limit [10-50000]: ", 10, 50000);
    }
    
    const std::string csvFilename = "pid_result.csv";
    std::ofstream csv(csvFilename);
    if (!csv.is_open()) {
        std::cerr << "Could not create file " << csvFilename << " for writing\n";
        return 1;
    }
    csv << "t;w;e;u;y\n";

    std::cout << "\n" << std::string(62, '-') << "\n";
    std::cout << " Step |  Time [s] |   Target w   |    Error e   |   Control u  |   Output y   \n";
    std::cout << std::string(62, '-') << "\n";

    double y = 0.0;
    int step = 0;
    bool converged = false;

    std::cout << std::fixed << std::setprecision(4);
    csv << std::fixed << std::setprecision(6);

    for (step = 0; step < maxSteps; ++step) {
        const double t = step * dt;
        const double error = targetW - y;

        const double u = pid.compute(targetW, y);

        std::cout << std::setw(5) << step << " | "
            << std::setw(9) << t << " | "
            << std::setw(12) << targetW << " | "
            << std::setw(12) << error << " | "
            << std::setw(12) << u << " | "
            << std::setw(12) << y << "\n";

        csv << t << ";" << targetW << ";" << error << ";" << u << ";" << y << "\n";

        if (mode == 2 && std::abs(error) <= epsilon && step > 5) {
            converged = true;
            break;
        }

        y = plant->nextStep(u);
    }

    csv.close();

    std::cout << std::string(62, '-') << "\n";
    if (mode == 2) {
        if (converged) {
            std::cout << "Converged within tolerance epsilon = "
                << epsilon << " at step " << step << "\n";
        }
        else {
            std::cout << "Reached maximum steps limit ("
                << maxSteps << ") without reaching epsilon\n";
        }
    }
    std::cout << "Results exported to: " << csvFilename << "\n\n";

    return 0;
}
