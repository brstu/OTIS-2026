/**
 * @file main.cpp
 * @brief Консольная программа: ПИД-регулирование выбранного объекта управления.
 */
#ifdef _WIN32
#include <windows.h>
#endif

#include <array>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <sstream>
#include <string>

#include "CsvExport.h"
#include "Metrics.h"
#include "PidController.h"
#include "Plant.h"

namespace {

constexpr double kDt = 0.1;
constexpr std::size_t kConsoleRows = 40;
const char* const kCsvName = "results.csv";

template <typename T>
T promptDefault(const std::string& prompt, T defaultVal) {
    while (true) {
        std::cout << prompt << " [по умолчанию " << defaultVal << "]: ";
        std::string line;
        if (!std::getline(std::cin, line)) {
            return defaultVal;
        }
        if (line.empty()) {
            return defaultVal;
        }
        std::istringstream iss(line);
        T value{};
        if ((iss >> value) && (iss >> std::ws).eof() && std::isfinite(static_cast<double>(value))) {
            return value;
        }
        std::cout << "Некорректное значение. Повторите ввод или нажмите Enter.\n";
    }
}

int promptChoiceDefault(const std::string& prompt, int lo, int hi, int defaultVal) {
    int value = promptDefault<int>(prompt, defaultVal);
    while (value < lo || value > hi) {
        std::cout << "Введите число от " << lo << " до " << hi << ".\n";
        value = promptDefault<int>(prompt, defaultVal);
    }
    return value;
}

std::unique_ptr<IPlant> buildPlant(double initialOutput) {
    std::cout << "\n1. Выбор объекта управления (модели ЛР №1):\n"
              << "  1) Model 1.10 (линейная с запаздыванием): y(k+1) = a1*y(k) + b1*u(k) + b2*u(k-2)\n"
              << "  2) Model 2.2  (насыщение): y(k+1) = a*y(k) + b*sat(u(k))\n"
              << "  3) Model 3.4  (дифференциальная): dy/dt = -a*y^2 + u\n";

    const int choice = promptChoiceDefault("Выберите модель (1-3)", 1, 3, 1);

    std::cout << "\n2. Параметры выбранной модели:\n";
    if (choice == 1) {
        const double a1 = promptDefault<double>("  Коэффициент a1", 0.9);
        const double b1 = promptDefault<double>("  Коэффициент b1", 0.02);
        const double b2 = promptDefault<double>("  Коэффициент b2", 0.08);
        return makeLinearPlant(a1, b1, b2, kDt, initialOutput);
    }

    if (choice == 2) {
        const double a = promptDefault<double>("  Коэффициент a", 0.9);
        const double b = promptDefault<double>("  Коэффициент b", 0.1);
        double uMin = promptDefault<double>("  Нижний предел насыщения объекта", 0.0);
        double uMax = promptDefault<double>("  Верхний предел насыщения объекта", 100.0);
        while (uMin > uMax) {
            std::cout << "Нижний предел не должен превышать верхний.\n";
            uMin = promptDefault<double>("  Нижний предел насыщения объекта", 0.0);
            uMax = promptDefault<double>("  Верхний предел насыщения объекта", 100.0);
        }
        return makeSaturationPlant(a, b, uMin, uMax, kDt, initialOutput);
    }

    const double a = promptDefault<double>("  Коэффициент a", 0.02);
    return makeDifferentialPlant(a, kDt, initialOutput);
}

PidParams buildPidParams() {
    std::cout << "\n3. Настройка ПИД-регулятора и ограничений актуатора:\n";

    PidParams params;
    params.kp = promptDefault<double>("  Пропорциональный коэффициент Kp", 2.5);
    params.ki = promptDefault<double>("  Интегральный коэффициент Ki", 2.5);
    params.kd = promptDefault<double>("  Дифференциальный коэффициент Kd", 0.2);
    params.dt = kDt;

    double uMin = promptDefault<double>("  Нижний предел управления uMin", 0.0);
    double uMax = promptDefault<double>("  Верхний предел управления uMax", 100.0);
    while (uMin > uMax) {
        std::cout << "uMin должен быть <= uMax.\n";
        uMin = promptDefault<double>("  Нижний предел управления uMin", 0.0);
        uMax = promptDefault<double>("  Верхний предел управления uMax", 100.0);
    }
    params.uMin = uMin;
    params.uMax = uMax;
    return params;
}

LoopConfig buildLoopConfig() {
    std::cout << "\n4. Выбор режима симуляции:\n"
              << "  1) Режим А - фиксированное число шагов n\n"
              << "  2) Режим Б - до достижения установившегося режима |e| <= epsilon\n";

    LoopConfig config;
    config.dt = kDt;

    if (promptChoiceDefault("Выберите режим (1-2)", 1, 2, 1) == 1) {
        config.mode = SimulationMode::FixedSteps;
        config.steps = static_cast<std::size_t>(
            promptChoiceDefault("  Количество шагов n (1-100000)", 1, 100000, 100));
    } else {
        config.mode = SimulationMode::UntilSteadyState;
        double epsilon = promptDefault<double>("  Допуск epsilon (>0)", 0.05);
        while (epsilon <= 0.0) {
            epsilon = promptDefault<double>("  Допуск epsilon (>0)", 0.05);
        }
        config.epsilon = epsilon;
        config.maxSteps = 100000;
    }
    return config;
}

void printBoxedTable(std::ostream& out, const LoopResult& result, std::size_t maxRows) {
    const std::size_t total = result.size();
    const std::size_t rowsToPrint = (maxRows < total) ? maxRows : total;

    const std::string border =
        "+--------+----------+------------+------------+------------+------------+";

    out << border << '\n';
    out << "| " << std::left  << std::setw(6)  << "Step"
        << " | " << std::right << std::setw(8)  << "Time, s"
        << " | " << std::right << std::setw(10) << "Setpoint"
        << " | " << std::right << std::setw(10) << "Output"
        << " | " << std::right << std::setw(10) << "Control"
        << " | " << std::right << std::setw(10) << "Error"
        << " |\n";
    out << border << '\n';

    const auto oldFlags = out.flags();
    const auto oldPrec = out.precision();
    out << std::fixed;

    for (std::size_t i = 0; i < rowsToPrint; ++i) {
        out << "| " << std::left  << std::setw(6)  << i
            << " | " << std::right << std::setw(8)  << std::setprecision(2) << result.time[i]
            << " | " << std::right << std::setw(10) << std::setprecision(4) << result.setpoint[i]
            << " | " << std::right << std::setw(10) << std::setprecision(4) << result.output[i]
            << " | " << std::right << std::setw(10) << std::setprecision(4) << result.control[i]
            << " | " << std::right << std::setw(10) << std::setprecision(4) << result.error[i]
            << " |\n";
    }

    out.flags(oldFlags);
    out.precision(oldPrec);

    out << border << '\n';
    if (rowsToPrint < total) {
        out << "Показано первых " << rowsToPrint << " из " << total
            << " шагов (полная таблица сохранена в " << kCsvName << ").\n";
    }
}

void printMetrics(const LoopResult& result) {
    if (result.size() == 0 || result.setpoint.front() == 0.0) {
        return;
    }

    const StepMetrics m = computeMetrics(result);
    const std::string border = "+---------------------------+--------------+";

    std::cout << "\nПоказатели качества переходного процесса:\n"
              << border << '\n'
              << "| " << std::left << std::setw(25) << "Метрика"
              << " | " << std::right << std::setw(12) << "Значение" << " |\n"
              << border << '\n'
              << std::fixed << std::setprecision(4)
              << "| " << std::left << std::setw(25) << "Overshoot (%)"
              << " | " << std::right << std::setw(12) << m.overshootPercent << " |\n"
              << "| " << std::left << std::setw(25) << "Rise time 90% (s)"
              << " | " << std::right << std::setw(12) << m.riseTime << " |\n"
              << "| " << std::left << std::setw(25) << "Settling time 2% (s)"
              << " | " << std::right << std::setw(12) << m.settlingTime << " |\n"
              << "| " << std::left << std::setw(25) << "Steady-state error"
              << " | " << std::right << std::setw(12) << m.steadyStateError << " |\n"
              << border << '\n';
}

void launchPlot(bool showWindow) {
    const std::string flag = showWindow ? " --show" : "";
    constexpr std::array commands = {
        "python src/plot.py ",
        "py src/plot.py ",
        "python ../src/plot.py ",
        "py ../src/plot.py "
    };

    for (const char* prefix : commands) {
        const std::string cmd = std::string(prefix) + kCsvName + flag;
        if (std::system(cmd.c_str()) == 0) {
            return;
        }
    }
}

bool shouldShowPlot() {
#ifdef _WIN32
    const char* rawCmd = GetCommandLineA();
    if (rawCmd != nullptr && std::string(rawCmd).find("--no-show") != std::string::npos) {
        return false;
    }
#endif
    return true;
}

}  // namespace

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    const bool showPlot = shouldShowPlot();

    std::cout << "=== ЛР №3 (ОТИС): дискретный ПИД-регулятор температуры ===\n";

    const double initialOutput = promptDefault<double>("Начальная температура y(0)", 0.0);
    const auto plant = buildPlant(initialOutput);
    const PidParams pidParams = buildPidParams();
    const double setpoint = promptDefault<double>("\nЦелевая температура (уставка w)", 50.0);
    const LoopConfig config = buildLoopConfig();

    PidController controller(pidParams);
    const LoopResult result = runControlLoop(*plant, controller, setpoint, config);

    std::cout << "\nОбъект: " << plant->name() << "\n\n";
    printBoxedTable(std::cout, result, kConsoleRows);

    if (result.diverged) {
        std::cout << "\nWARNING: the output became infinite or NaN - the closed loop is unstable.\n";
    }
    if (config.mode == SimulationMode::UntilSteadyState) {
        std::cout << (result.settled ? "\nSteady state reached after "
                                     : "\nSteady state NOT reached within ")
                  << result.size() << " steps.\n";
    }
    printMetrics(result);

    if (writeCsv(kCsvName, result)) {
        std::cout << "\nРезультаты сохранены в файл: " << kCsvName << "\n";
        std::cout << "Построение графика...\n";
        launchPlot(showPlot);
    } else {
        std::cout << "\nCannot create " << kCsvName << "\n";
        return 1;
    }
    return 0;
}