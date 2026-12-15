
#include <cstdlib>
#include <cmath>
#include <iostream>
#include <limits>
#include <string>

#ifdef _WIN32
#include <windows.h>
#endif

#include "Model.h"
#include "Model1_9.h"
#include "Model2_6.h"
#include "Model3_9.h"
#include "simulation.hpp"

static double readDouble(const char* prompt, double defaultValue) {
    double value;
    std::cout << prompt << " [" << defaultValue << "]: ";

    if (!(std::cin >> value) || !std::isfinite(value)) {
        std::cin.clear();
        std::cin.ignore(
            (std::numeric_limits<std::streamsize>::max)(), '\n');
        return defaultValue;
    }

    return value;
}

static int readInt(const char* prompt, int defaultValue,
                   int minValue, int maxValue) {
    int value;
    std::cout << prompt << " [" << defaultValue << "]: ";

    if (!(std::cin >> value) ||
        value < minValue || value > maxValue) {
        std::cin.clear();
        std::cin.ignore(
            (std::numeric_limits<std::streamsize>::max)(), '\n');
        return defaultValue;
    }

    return value;
}

int main() {

#ifdef _WIN32
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);

    wchar_t exePath[MAX_PATH];
    GetModuleFileNameW(nullptr, exePath, MAX_PATH);

    std::wstring directory(exePath);
    size_t position = directory.find_last_of(L"\\/");

    if (position != std::wstring::npos) {
        directory.resize(position);
        SetCurrentDirectoryW(directory.c_str());
    }
#endif

    std::cout << "Лабораторная работа №3\n";
    std::cout << "Вариант 30\n\n";

    std::cout << "Выберите модель:\n";
    std::cout << "1. Модель 1.9\n";
    std::cout << "2. Модель 2.6\n";
    std::cout << "3. Модель 3.9\n\n";

    int choice = readInt("Ваш выбор", 1, 1, 3);

    std::unique_ptr<Model> model;
    std::string csvFile;
    std::string graphFile;

    if (choice == 1) {
        std::cout << "\nПараметры модели 1.9:\n";

        double a1 = readDouble("a1", 0.5);
        double a2 = readDouble("a2", 0.3);
        double a3 = readDouble("a3", 0.1);
        double b1 = readDouble("b1", 1.0);

        model = std::make_unique<Model1_9>(
            a1, a2, a3, b1);

        csvFile = "results_model_1_9.csv";
        graphFile = "plot_model_1_9.png";
    }
    else if (choice == 2) {
        std::cout << "\nПараметры модели 2.6:\n";

        double a1 = readDouble("a1", 0.4);
        double a2 = readDouble("a2", 0.2);
        double b = readDouble("b", 0.8);

        model = std::make_unique<Model2_6>(
            a1, a2, b);

        csvFile = "results_model_2_6.csv";
        graphFile = "plot_model_2_6.png";
    }
    else {
        std::cout << "\nПараметры модели 3.9:\n";

        double b = readDouble("b", 0.5);

        model = std::make_unique<Model3_9>(b);

        csvFile = "results_model_3_9.csv";
        graphFile = "plot_model_3_9.png";
    }

    std::cout << "\nПараметры ПИД-регулятора:\n";

    PIDGains gains{
        readDouble("Kp", 0.8),
        readDouble("Ki", 0.15),
        readDouble("Kd", 0.02),
        readDouble("Шаг dt", 0.1)
    };

    if (gains.dt <= 0.0) {
        gains.dt = 0.1;
    }

    double uMin = readDouble("Минимум управления", -2.0);
    double uMax = readDouble("Максимум управления", 2.0);

    if (uMin > uMax) {
        std::swap(uMin, uMax);
    }

    ActuatorLimits limits{
        uMin,
        uMax,
        readInt("Anti-Windup (1 - да, 0 - нет)", 1, 0, 1) == 1
    };

    SimulationSettings settings;

    settings.stopMode = static_cast<StopMode>(
        readInt("Режим: 1 - фиксированные шаги, 2 - по точности",
                1, 1, 2));

    settings.maxSteps =
        readInt("Количество шагов", 100, 1, 100000);

    settings.tolerance =
        readDouble("Допустимая ошибка", 0.01);

    settings.setpoint =
        readDouble("Заданное значение", 1.0);

    settings.dt = gains.dt;

    settings.initialY =
        readDouble("Начальное значение y0", 0.0);

    PIDController controller(gains, limits);

    SimulationResult result =
        Simulation::run(*model, controller, settings);

    std::cout << "\nМодель: " << model->getName() << '\n';

    Simulation::printTable(result);

    if (Simulation::saveCsv(result, csvFile)) {
        std::cout << "\nРезультаты сохранены: "
                  << csvFile << '\n';
    }

    Simulation::release(result);

    std::cout << "\nПостроение графика...\n";

#ifdef _WIN32
    std::string command =
        "python plot_results.py " + csvFile + " " + graphFile;

    int plotResult = std::system(command.c_str());

    if (plotResult != 0) {
        command = "py -3 plot_results.py " +
                  csvFile + " " + graphFile;
        plotResult = std::system(command.c_str());
    }
#else
    std::string command =
        "python3 plot_results.py " + csvFile + " " + graphFile;

    int plotResult = std::system(command.c_str());
#endif

    if (plotResult != 0) {
        std::cout << "Ошибка построения графика.\n";
        std::cout << "Проверь Python и matplotlib.\n";
    }

    return 0;
}
