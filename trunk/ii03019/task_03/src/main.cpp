/**
 * @file main.cpp
 * @brief Точка входа. Моделирование САУ с ПИД-регулятором.
 */
#include <iostream>
#include <cmath>
#include <iomanip>
#include <fstream>
#include <cstdio>
#include <memory>

#include "../../task_02/src/StabilityAnalyzer.h"
#include "PIDController.h"
#include "Plants.h"
#include "Plotter.h"

double getDouble(const std::string& text);
int getInt(const std::string& text, int minVal, int maxVal);
std::unique_ptr<IPlant> createPlant(int user_choice);
PIDController createPid();
void selectMode(int& mode, int& n, double& eps);
void simulate(IPlant& plant, PIDController& pid, double w, int mode, int n, double eps, std::ofstream& file);

int main() {
    std::remove("pid_result.csv");
    std::cout << "Choose controlled plant:" << std::endl;
    std::cout << " 1 - Linear Model (from Lab 1)" << std::endl;
    std::cout << " 2 - Non-linear Model (from Lab 1)" << std::endl;
    std::cout << " 3 - Differential Equation (from Lab 1)" << std::endl;
    int user_choice = getInt("Your choice: ", 1, 3);

    std::unique_ptr<IPlant> plant = createPlant(user_choice);
    if (!plant) return 1;

    PIDController pid = createPid();

    double w = getDouble("Target value w (setpoint) = ");

    int mode;
    int n;
    double eps = 0;
    selectMode(mode, n, eps);

    std::cout << std::setw(5)  << "t"
              << std::setw(12) << "w"
              << std::setw(12) << "e(t)"
              << std::setw(12) << "u(t)"
              << std::setw(12) << "y(t)" << std::endl;
    std::cout << std::string(53, '-') << std::endl;

    std::ofstream file("pid_result.csv");
    if (!file) {
        std::cout << "Error: cannot create pid_result.csv" << std::endl;
        return 1;
    }
    file << "t;w;e;u;y" << std::endl;
    file << std::fixed << std::setprecision(4);

    simulate(*plant, pid, w, mode, n, eps, file);
    file.close();

    std::cout << std::endl << "Data saved to pid_result.csv" << std::endl;

    if (Plotter::is_gnuplot_available()) {
        Plotter::plot_results("pid_result.csv", "graph.png");
        std::cout << "Graph saved to graph.png" << std::endl;
    } else {
        std::cout << "gnuplot not found in PATH — graph skipped." << std::endl;
    }

    return 0;
}

std::unique_ptr<IPlant> createPlant(int user_choice) {
    switch(user_choice) {
        case 1: {
            std::cout << "Linear Model: y(t+1) = a*y(t) + b1*u(t) + b2*u(t-1) + b3*u(t-2)" << std::endl;
            double a = getDouble("a = ");
            double b1 = getDouble("b1 = ");
            double b2 = getDouble("b2 = ");
            double b3 = getDouble("b3 = ");
            std::cout << std::endl;

            if (!StabilityAnalyzer::isStable(a)) {
                std::cout << "System is unstable! |a| >= 1" << std::endl;
                std::cout << "Simulate unstable plant? (Y/N): ";
                std::string answer;
                std::cin >> answer;
                if (!(answer == "y" || answer == "Y")) {
                    std::cout << "Simulation cancelled." << std::endl;
                    return nullptr;
                }
            } else {
                std::cout << "System is stable. |a| < 1" << std::endl;
            }
            return std::make_unique<LinearPlant>(a, b1, b2, b3);
        }
        case 2: {
            std::cout << "Non-linear Model: y(t+1) = a*y(t) - b*y(t-1)^2 + c*u(t) + d*sin(u(t-1))" << std::endl;
            double a = getDouble("a = ");
            double b = getDouble("b = ");
            double c = getDouble("c = ");
            double d = getDouble("d = ");
            return std::make_unique<NonLinearPlant>(a, b, c, d);
        }
        case 3: {
            std::cout << "Differential Equation: dy/dt = b*sin(u)" << std::endl;
            double b = getDouble("b = ");
            double dt = getDouble("dt = ");
            return std::make_unique<DiffEqPlant>(b, dt);
        }
        default: return nullptr;
    }
}

PIDController createPid() {
    std::cout << std::endl << "PID controller settings:" << std::endl;
    double Kp = getDouble("Kp = ");
    double Ki = getDouble("Ki = ");
    double Kd = getDouble("Kd = ");
    double dt;
    while (true) {
        dt = getDouble("dt = ");
        if (dt > 0) break;
        std::cout << "dt must be positive!" << std::endl;
    }
    double uMin, uMax;
    while (true) {
        uMin = getDouble("uMin = ");
        uMax = getDouble("uMax = ");
        if (uMin < uMax) break;
        std::cout << "uMin must be less than uMax!" << std::endl;
    }
    return PIDController(Kp, Ki, Kd, dt, uMin, uMax);
}

void selectMode(int& mode, int& n, double& eps) {
    std::cout << "Choose simulation mode:" << std::endl;
    std::cout << " 1 - fixed number of steps" << std::endl;
    std::cout << " 2 - until |e| < eps" << std::endl;
    mode = getInt("Your choice: ", 1, 2);
    if (mode == 1) {
        n = getInt("Input number of steps: ", 1, 100000);
    } else {
        while (true) {
            eps = getDouble("eps = ");
            if (eps > 0) break;
            std::cout << "eps must be positive!" << std::endl;
        }
        n = 100000;
    }
}

void simulate(IPlant& plant, PIDController& pid, double w, int mode, int n, double eps, std::ofstream& file) {
    double y = 0;
    bool reached = false;
    for (int t = 0; t < n; t++) {
        double e = w - y;
        double u = pid.calculate(w, y);
        y = plant.step(u);
        std::cout << std::setw(5)  << t
                  << std::setw(12) << std::fixed << std::setprecision(4) << w
                  << std::setw(12) << e
                  << std::setw(12) << u
                  << std::setw(12) << y << std::endl;
        file << t << ";" << w << ";" << e << ";" << u << ";" << y << std::endl;
        if (mode == 2 && std::fabs(e) < eps) {
            reached = true;
            break;
        }
    }
    std::cout << std::endl;
    if (mode == 2) {
        if (reached)
            std::cout << "Steady state reached: |e| < eps." << std::endl;
        else
            std::cout << "WARNING: |e| >= eps within the step limit." << std::endl;
    }
}

double getDouble(const std::string& text) {
    double x;
    while(true) {
        std::cout << text;
        if (std::cin >> x) return x;
        std::cin.clear();
        std::cin.ignore(10000, '\n');
        std::cout << "Incorrect input! Try another number." << std::endl;
    }
}

int getInt(const std::string& text, int minVal, int maxVal) {
    int x;
    while (true) {
        std::cout << text;
        if ((std::cin >> x) && x >= minVal && x <= maxVal) return x;
        std::cin.clear();
        std::cin.ignore(10000, '\n');
        std::cout << "Enter integer from " << minVal << " to " << maxVal << "!" << std::endl;
    }
}