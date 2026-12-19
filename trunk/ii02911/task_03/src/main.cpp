#include <cstdlib>
#include <cmath>
#include <iostream>
#include <limits>
#include <memory>
#include <string>

#ifdef _WIN32
#include <windows.h>
#endif

#include "Model.h"
#include "Model1_9.h"
#include "Model2_6.h"
#include "Model3_9.h"
#include "simulation.hpp"

double readDouble(const char* prompt, double defaultValue) {
    double value;

    while (true) {
        std::cout << prompt << " [" << defaultValue << "]: ";

        if (std::cin >> value && std::isfinite(value)) {
            return value;
        }

        std::cout << "Некорректное значение. Повторите ввод.\n";
        std::cin.clear();
        std::cin.ignore(
            (std::numeric_limits<std::streamsize>::max)(), '\n');
    }
}

int readInt(const char* prompt, int minValue, int maxValue,
            int defaultValue) {
    int value;

    while (true) {
        std::cout << prompt << " [" << defaultValue << "]: ";

        if (std::cin >> value &&
            value >= minValue && value <= maxValue) {
            return value;
        }

        std::cout << "Введите целое число от "
                  << minValue << " до " << maxValue << ".\n";

        std::cin.clear();
        std::cin.ignore(
            (std::numeric_limits<std::streamsize>::max)(), '\n');
    }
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

    std::cout << "============================================\n";
    std::cout << "          ЛАБОРАТОРНАЯ РАБОТА №3\n";
    std::cout << "                 ВАРИАНТ 30\n";
    std::cout << "============================================\n\n";

    std::cout << "Выберите модель:\n";
    std::cout << "1. Модель 1.9\n";
    std::cout << "2. Модель 2.6\n";
    std::cout << "3. Модель 3.9\n\n";

    int choice = readInt("Ваш выбор", 1, 3, 1);

    std::unique_ptr<Model> model;
    std::string csvFile;
    std::string graphFile;
    const char* modelName = nullptr;

    if (choice == 1) {
        std::cout << "\nПараметры модели 1.9:\n";

        double a1 = readDouble("a1", 0.5);
        double a2 = readDouble("a2", 0.3);
        double a3 = readDouble("a3", 0.1);
        double b1 = readDouble("b1", 1.0);

        model = std::make_unique<Model1_9>(a1, a2, a3, b1);

        modelName = "Model 1.9 - Three-Step Moving Average State Model";
        csvFile = "results_model_1_9.csv";
        graphFile = "plot_model_1_9.png";
    }
    else if (choice == 2) {
        std::cout << "\nПараметры модели 2.6:\n";

        double a1 = readDouble("a1", 0.4);
        double a2 = readDouble("a2", 0.2);
        double b = readDouble("b", 0.8);

        model = std::make_unique<Model2_6>(a1, a2, b);

        modelName = "Model 2.6";
        csvFile = "results_model_2_6.csv";
        graphFile = "plot_model_2_6.png";
    }
    else {
        std::cout << "\nПараметры модели 3.9:\n";

        double b = readDouble("b", 0.5);

        model = std::make_unique<Model3_9>(b);

        modelName = "Model 3.9";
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
        std::cout << "Шаг dt должен быть положительным. Используется 0.1.\n";
        gains.dt = 0.1;
    }

    double uMin = readDouble("Минимум управления", -2.0);
    double uMax = readDouble("Максимум управления", 2.0);

    if (uMin > uMax) {
        double temp = uMin;
        uMin = uMax;
        uMax = temp;
    }

    ActuatorLimits limits{
        uMin,
        uMax,
        readInt("Anti-Windup (1 - да, 0 - нет)", 0, 1, 1) == 1
    };

    SimulationSettings settings{};

    std::cout << "\nВыберите режим моделирования:\n";
    std::cout << "1. Фиксированное количество шагов\n";
    std::cout << "2. До достижения заданной точности\n\n";

    int mode = readInt("Ваш выбор", 1, 2, 1);

    if (mode == 1) {
        settings.stopMode = StopMode::FixedSteps;
        settings.maxSteps = readInt(
            "Введите количество шагов", 1, 100000, 100);
    }
    else {
        settings.stopMode = StopMode::ByTolerance;
        settings.tolerance = readDouble(
            "Введите допустимую ошибку", 0.01);

        while (settings.tolerance <= 0.0) {
            std::cout << "Ошибка должна быть больше нуля.\n";
            settings.tolerance = readDouble(
                "Введите допустимую ошибку", 0.01);
        }

        settings.maxSteps = 100000;
    }

    settings.setpoint = readDouble("Заданное значение", 1.0);
    settings.dt = gains.dt;
    settings.initialY = readDouble("Начальное значение y0", 0.0);

    PIDController controller(gains, limits);

    SimulationResult result =
        Simulation::run(*model, controller, settings);

    std::cout << "\nМодель: " << modelName << '\n';

    if (mode == 1) {
        std::cout << "Режим: фиксированное количество шагов\n";
        std::cout << "Количество шагов: " << settings.maxSteps << '\n';
    }
    else {
        std::cout << "Режим: остановка по точности\n";
        std::cout << "Допустимая ошибка: "
                  << settings.tolerance << '\n';

        if (result.reachedTolerance) {
            std::cout << "Точность достигнута.\n";
        }
        else {
            std::cout << "Допустимая точность не достигнута "
                         "за предельное количество шагов.\n";
        }
    }

    Simulation::printTable(result);

    if (Simulation::saveCsv(result, csvFile)) {
        std::cout << "\nРезультаты сохранены: "
                  << csvFile << '\n';
    }
    else {
        std::cout << "\nНе удалось сохранить CSV-файл.\n";
    }

    Simulation::release(result);

    std::cout << "\nПостроение графика...\n";

    int plotResult = 0;

#ifdef _WIN32
    std::string command =
        "python plot_results.py " + csvFile + " " + graphFile;

    plotResult = std::system(command.c_str());

    if (plotResult != 0) {
        command = "py -3 plot_results.py " +
                  csvFile + " " + graphFile;
        plotResult = std::system(command.c_str());
    }
#else
    std::string command =
        "python3 plot_results.py " + csvFile + " " + graphFile;

    plotResult = std::system(command.c_str());
#endif

    if (plotResult != 0) {
        std::cout << "Ошибка построения графика.\n";
        std::cout << "Проверь Python и matplotlib.\n";
    }

    return 0;
}
