#include <iostream>
#include <fstream>
#include <cmath>
#include <iomanip>
#include <cstdlib>
#include <clocale>
#include <string>
#include "LinearModel.h"
#include "NonLinearModel.h"
#include "DiffEqModel.h"
#include "PIDController.h"

using namespace std;

int main() {
    setlocale(LC_ALL, "Russian");

    int modelChoice;
    cout << "Выберите объект управления (1-Линейная, 2-Нелинейная, 3-Диффур): ";
    cin >> modelChoice;
    cin.clear(); cin.ignore(10000, '\n');

    double Kp;
    double Ki;
    double Kd;
    cout << "Выберите Kp, Ki, Kd (через пробел): ";
    cin >> Kp >> Ki >> Kd;
    cin.clear(); cin.ignore(10000, '\n');

    double u_min;
    double u_max;
    cout << "Выберите границы (min, max): ";
    cin >> u_min >> u_max;
    cin.clear(); cin.ignore(10000, '\n');

    double dt = 0.1;
    LinearModel linModel(0.5, 0.2, 0.1, 1.0);
    NonLinearModel nonlinModel(0.5, 0.5);
    DiffEqModel diffModel(0.1, dt);
    PIDController pid(Kp, Ki, Kd, dt, u_min, u_max);

    int mode;
    cout << "Выберите режим (1-Фикс. шаги, 2-До ошибки): ";
    cin >> mode;

    int steps = 20;
    if (mode == 1) {
        cout << "Введите количество шагов: ";
        cin >> steps;
    }

    double target_error = 0.0;
    if (mode == 2) {
        cout << "Введите достижимую ошибку: ";
        cin >> target_error;
        cin.clear(); cin.ignore(10000, '\n');
    }

    ofstream outFile("results_pid.csv");
    outFile << "Step;Setpoint;Output;Control\n";

    cout << "\n" << setw(6) << "Step"
        << setw(12) << "Setpoint"
        << setw(12) << "Output"
        << setw(12) << "Control"
        << setw(12) << "Error" << "\n";
    cout << string(54, '-') << "\n";

    double y = 0.0;
    int t = 0;
    bool isFinished = false;

    while (!isFinished) {
        double setpoint = 10.0;
        double error = setpoint - y;

        if (mode == 2 && std::abs(error) < target_error) {
            isFinished = true;
        }
        else {
            double u = pid.calculate(setpoint, y);
            if (modelChoice == 1) y = linModel.step(u);
            else if (modelChoice == 2) y = nonlinModel.step(u);
            else if (modelChoice == 3) y = diffModel.step(u);

            outFile << t << ";" << setpoint << ";" << y << ";" << u << "\n";

            cout << setw(6) << t
                << setw(12) << fixed << setprecision(3) << setpoint
                << setw(12) << y
                << setw(12) << u
                << setw(12) << (setpoint - y) << "\n";

            t++;

            if (mode == 1 && t >= steps) isFinished = true;
            if (mode == 2 && t >= 5000) isFinished = true;
        }
    }

    outFile.close();
    system("python plot_results.py");
    system("start result_pid.png");
    return 0;
}