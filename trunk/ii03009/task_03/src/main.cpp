/// @file main.cpp
/// @brief Замкнутая система управления с ПИД-регулятором для объектов варианта 8:

#include <cmath>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <string>

#ifdef _WIN32
#include <windows.h>
#endif

#include "../../task_01/src/Model.h"
#include "../../task_01/src/Model1_8.h"
#include "../../task_01/src/Model2_10.h"
#include "../../task_01/src/Model3_2.h"
#include "pid_regulator.h"
#include "stability.h"

namespace {

double inputDouble(const std::string& label) {
    double val = 0.0;
    while (true) {
        std::cout << label;
        if (std::cin >> val) {
            return val;
        }
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Ошибка ввода: ожидается вещественное число.\n";
    }
}

int inputIntInRange(const std::string& label, int low, int high) {
    int val = 0;
    while (true) {
        std::cout << label;
        if ((std::cin >> val) && val >= low && val <= high) {
            return val;
        }
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Ошибка ввода: требуется целое число в диапазоне ["
                  << low << "; " << high << "].\n";
    }
}

double inputPositiveDouble(const std::string& label) {
    double val = 0.0;
    do {
        val = inputDouble(label);
        if (val <= 0.0) {
            std::cout << "Значение должно быть строго больше нуля.\n";
        }
    } while (val <= 0.0);
    return val;
}

std::unique_ptr<Model> createSelectedPlant(int plantType) {
    if (plantType == 1) {
        std::cout << "\nПараметры линейной модели 1.8:\n";
        const double a1 = inputDouble("  a1 = ");
        const double a2 = inputDouble("  a2 = ");
        const double b1 = inputDouble("  b1 = ");
        const double b2 = inputDouble("  b2 = ");

        std::cout << '\n';
        printStabilityCheck(a1, a2, std::cout);
        std::cout << '\n';

        if (!stable18(a1, a2)) {
            std::cout << "Внимание: объект неустойчив. Продолжить расчёт? (y/n): ";
            std::string reply;
            std::cin >> reply;
            if (reply != "y" && reply != "Y") {
                return nullptr;
            }
        }
        return std::make_unique<Model1_8>(a1, a2, b1, b2);
    }

    if (plantType == 2) {
        std::cout << "\nПараметры нелинейной модели 2.10:\n";
        const double a = inputDouble("  a = ");
        const double b = inputDouble("  b = ");
        return std::make_unique<Model2_10>(a, b);
    }

    std::cout << "\nПараметры интегрирующей модели 3.2:\n";
    const double b = inputDouble("  b = ");
    return std::make_unique<Model3_2>(b);
}

PidRegulator configurePid() {
    std::cout << "\nКоэффициенты и ограничения ПИД-регулятора:\n";
    const double kp = inputDouble("  Kp = ");
    const double ki = inputDouble("  Ki = ");
    const double kd = inputDouble("  Kd = ");
    const double dt = inputPositiveDouble("  dt (шаг квантования) = ");

    double uMin = inputDouble("  uMin = ");
    double uMax = inputDouble("  uMax = ");
    while (uMin >= uMax) {
        std::cout << "Нижняя граница uMin должна быть меньше uMax.\n";
        uMin = inputDouble("  uMin = ");
        uMax = inputDouble("  uMax = ");
    }

    return PidRegulator(kp, ki, kd, dt, uMin, uMax);
}

void executeSimulation(Model& plant, PidRegulator& pid, double setpoint,
                       bool stopByAccuracy, int maxTicks, double tolerance,
                       std::ofstream& csvOut) {
    double y = 0.0;
    double uPrev1 = 0.0;
    double uPrev2 = 0.0;
    bool converged = false;

    std::cout << std::fixed << std::setprecision(4);
    csvOut << std::fixed << std::setprecision(4);

    for (int tick = 0; tick < maxTicks; ++tick) {
        const double error = setpoint - y;
        const double control = pid.compute(setpoint, y);
        y = plant.calculateStep(control, uPrev1, uPrev2);

        uPrev2 = uPrev1;
        uPrev1 = control;

        std::cout << std::setw(6) << tick << " |"
                  << std::setw(11) << setpoint << "  |"
                  << std::setw(11) << error << "  |"
                  << std::setw(11) << control << "  |"
                  << std::setw(11) << y << '\n';

        csvOut << tick << ';' << setpoint << ';' << error << ';'
               << control << ';' << y << '\n';

        if (stopByAccuracy && std::fabs(error) < tolerance) {
            converged = true;
            break;
        }
    }

    if (stopByAccuracy) {
        std::cout << '\n'
                  << (converged ? "Установившийся режим достигнут: |e| < eps.\n"
                                : "Предупреждение: точность eps не достигнута за лимит тактов.\n");
    }
}

} // namespace

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
#endif

    std::remove("pid_result.csv");

    std::cout << "ЛР3. ПИД-регулятор (вариант 8). Выберите объект управления:\n"
              << " 1 - модель 1.8 (линейная): y(t+1) = a1*y(t) + a2*y(t-1) + b1*u(t) + b2*u(t-1)\n"
              << " 2 - модель 2.10 (нелинейная): y(t+1) = a*tanh(y(t)) + b*u(t)^3\n"
              << " 3 - модель 3.2 (интегрирующая): y(t+1) = y(t) + b*u(t)\n";
    const int choice = inputIntInRange("Ваш выбор: ", 1, 3);

    std::unique_ptr<Model> plant = createSelectedPlant(choice);
    if (!plant) {
        std::cout << "Симуляция отменена пользователем.\n";
        return 0;
    }

    PidRegulator pid = configurePid();
    const double w = inputDouble("Задание w = ");

    std::cout << "\nРежим симуляции:\n"
              << " 1 - режим А: фиксированное число тактов n\n"
              << " 2 - режим Б: до установления |e| < eps\n";
    const int mode = inputIntInRange("Ваш выбор: ", 1, 2);

    const bool byAccuracy = (mode == 2);
    const int maxSteps = byAccuracy ? 100000 : inputIntInRange("Число тактов n: ", 1, 100000);
    const double eps = byAccuracy ? inputPositiveDouble("Точность eps: ") : 0.0;

    std::ofstream csv("pid_result.csv");
    if (!csv) {
        std::cerr << "Ошибка: не удалось открыть pid_result.csv для записи.\n";
        return 1;
    }
    csv << "t;w;e;u;y\n";

    std::cout << "\n  такт |  задание w |   ошибка e |  управл. u |   выход y\n"
              << std::string(62, '=') << '\n';

    executeSimulation(*plant, pid, w, byAccuracy, maxSteps, eps, csv);

    std::cout << std::string(62, '=') << '\n'
              << "Таблица записана в pid_result.csv\n"
              << "График: python plot.py\n";
    return 0;
}