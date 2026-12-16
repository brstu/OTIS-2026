/**
 * @file main.cpp
 * @brief Моделирование замкнутой системы регулирования температуры с дискретным ПИД-регулятором.
 *
 * Программа реализует оба режима работы из задания:
 *  - Режим А (FixedSteps): моделирование на заданном числе шагов;
 *  - Режим Б (UntilSteadyState): моделирование до выхода на установившийся режим |e(k)| <= epsilon.
 *
 * Поддерживает выбор объекта управления из 1-й лабораторной работы (модели 1.10, 2.2, 3.4),
 * интерактивный ввод параметров и сохранение результатов в CSV-файл для визуализации.
 */
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "ControlLoop.h"
#include "Metrics.h"
#include "PidController.h"
#include "Plant.h"

namespace {

/// Считывает значение типа T из строки или возвращает defaultValue при пустом вводе.
template <typename T>
T promptDefault(const std::string& label, T defaultValue) {
    while (true) {
        std::cout << label << " [" << defaultValue << "]: ";
        std::string line;
        if (!std::getline(std::cin, line)) {
            return defaultValue;
        }
        if (line.empty()) {
            return defaultValue;
        }
        std::istringstream iss(line);
        if (T value{}; (iss >> value) && (iss >> std::ws).eof() && std::isfinite(static_cast<double>(value))) {
            return value;
        }
        std::cout << "  Некорректный ввод, повторите.\n";
    }
}

/// Сохраняет траекторию замкнутой системы в CSV (step, time, setpoint, output, error, control).
bool saveCsv(const std::string& filename, const LoopResult& result) {
    std::ofstream file(filename);
    if (!file.is_open()) {
        return false;
    }

    file << "step,time,setpoint,output,error,control\n";
    file << std::fixed << std::setprecision(6);
    for (std::size_t k = 0; k < result.size(); ++k) {
        file << k << ','
             << result.time[k] << ','
             << result.setpoint[k] << ','
             << result.output[k] << ','
             << result.error[k] << ','
             << result.control[k] << '\n';
    }
    return file.good();
}

/// Печатает таблицу шагов моделирования в стандартный вывод.
void printTrajectory(const LoopResult& result, std::size_t maxRows = 30) {
    std::cout << "\n--- Траектория системы (показано до " << maxRows << " точек из "
              << result.size() << ") ---\n";
    std::cout << std::right
              << std::setw(6) << "k"
              << std::setw(10) << "t, с"
              << std::setw(12) << "w(k)"
              << std::setw(12) << "y(k)"
              << std::setw(12) << "e(k)"
              << std::setw(12) << "u(k)" << '\n';

    const std::size_t stride = result.size() > maxRows ? (result.size() / maxRows) : 1;
    std::cout << std::fixed << std::setprecision(4);
    for (std::size_t k = 0; k < result.size(); k += stride) {
        std::cout << std::setw(6) << k
                  << std::setw(10) << result.time[k]
                  << std::setw(12) << result.setpoint[k]
                  << std::setw(12) << result.output[k]
                  << std::setw(12) << result.error[k]
                  << std::setw(12) << result.control[k] << '\n';
    }
    if ((result.size() - 1) % stride != 0) {
        const std::size_t last = result.size() - 1;
        std::cout << std::setw(6) << last
                  << std::setw(10) << result.time[last]
                  << std::setw(12) << result.setpoint[last]
                  << std::setw(12) << result.output[last]
                  << std::setw(12) << result.error[last]
                  << std::setw(12) << result.control[last] << '\n';
    }
}

/// Печатает показатели качества переходного процесса.
void printMetrics(const LoopResult& result, const StepMetrics& m) {
    std::cout << "\n--- Показатели качества ---\n"
              << std::fixed << std::setprecision(4)
              << "  Установившееся значение: " << m.finalValue << '\n'
              << "  Статическая ошибка:      " << m.steadyStateError << '\n'
              << "  Максимум выхода:         " << m.peakValue << '\n'
              << "  Перерегулирование:       " << m.overshootPercent << " %\n"
              << "  Время нарастания (10-90%): "
              << (std::isnan(m.riseTime) ? std::string("не достигнуто") : std::to_string(m.riseTime) + " с") << '\n'
              << "  Время регулирования (2%):  "
              << (std::isnan(m.settlingTime) ? std::string("не достигнуто") : std::to_string(m.settlingTime) + " с") << '\n'
              << "  Статус сходимости:       " << (result.settled ? "вышел на режим" : "лимит шагов") << '\n';
}

/// Создаёт объект управления по выбору пользователя (модели 1.10, 2.2, 3.4 из ЛР №1).
std::unique_ptr<IPlant> createPlantInteractive(double dt) {
    std::cout << "\nВыберите объект управления (из ЛР №1):\n"
              << "  1 - Модель 1.10: линейная с запаздыванием y(k+1) = a1*y(k) + b1*u(k) + b2*u(k-1)\n"
              << "  2 - Модель 2.2:  нелинейная с насыщением y(k+1) = a*y(k) + b*sat(u(k))\n"
              << "  3 - Модель 3.4:  дифференциальная dy/dt = -a*y + b*u^2 (метод Эйлера)\n";
    const int choice = promptDefault("Номер модели (1-3)", 1);

    if (choice == 2) {
        const double a = promptDefault("  a (коэффициент инерции, |a|<1)", 0.9);
        const double b = promptDefault("  b (усиление по входу)", 0.1);
        const double uMin = promptDefault("  uMin (нижняя граница насыщения)", 0.0);
        const double uMax = promptDefault("  uMax (верхняя граница насыщения)", 100.0);
        return makeSaturationPlant(a, b, uMin, uMax, dt);
    }
    if (choice == 3) {
        const double a = promptDefault("  a (коэффициент затухания > 0)", 0.5);
        const double b = promptDefault("  b (коэффициент при u^2)", 0.02);
        return makeDifferentialPlant(a, b, dt);
    }
    const double a1 = promptDefault("  a1 (коэффициент обратной связи)", 0.9);
    const double b1 = promptDefault("  b1 (прямой коэффициент по u(k))", 0.02);
    const double b2 = promptDefault("  b2 (коэффициент запаздывания по u(k-1))", 0.08);
    return makeLinearPlant(a1, b1, b2, dt);
}

int runInteractive() {
    std::cout << "=== Лабораторная работа №3: Моделирование ПИД-регулятора ===\n"
              << "(Нажмите Enter, чтобы принять значение по умолчанию в скобках)\n";

    const double dt = promptDefault("Шаг дискретизации T0, с", 0.1);
    auto plant = createPlantInteractive(dt);

    std::cout << "\nПараметры дискретного ПИД-регулятора:\n";
    const double kp = promptDefault("  Kp (пропорциональный коэффициент)", 2.5);
    const double ki = promptDefault("  Ki (интегральный коэффициент)", 2.5);
    const double kd = promptDefault("  Kd (дифференциальный коэффициент)", 0.2);
    const double uMin = promptDefault("  uMin (нижнее ограничение управления)", 0.0);
    const double uMax = promptDefault("  uMax (верхнее ограничение управления)", 100.0);

    PidParams pidParams;
    pidParams.kp = kp;
    pidParams.ki = ki;
    pidParams.kd = kd;
    pidParams.dt = dt;
    pidParams.uMin = uMin;
    pidParams.uMax = uMax;
    PidController controller(pidParams);

    const double setpoint = promptDefault("\nЗаданное значение (уставка) w", 50.0);

    std::cout << "\nРежим моделирования:\n"
              << "  1 - Режим А: фиксированное число шагов N\n"
              << "  2 - Режим Б: до установившегося режима |e(k)| <= epsilon\n";
    const int modeChoice = promptDefault("Номер режима (1-2)", 1);

    LoopConfig config;
    config.dt = dt;
    if (modeChoice == 2) {
        config.mode = SimulationMode::UntilSteadyState;
        config.epsilon = promptDefault("  Точность epsilon", 0.05);
        config.maxSteps = static_cast<std::size_t>(promptDefault("  Максимум шагов (защита)", 2000));
    } else {
        config.mode = SimulationMode::FixedSteps;
        config.steps = static_cast<std::size_t>(promptDefault("  Число шагов N", 150));
    }

    const std::string csvPath = promptDefault("\nФайл для сохранения траектории CSV", std::string("pid_result.csv"));

    const LoopResult result = runControlLoop(*plant, controller, setpoint, config);
    const StepMetrics metrics = computeMetrics(result);

    printTrajectory(result);
    printMetrics(result, metrics);

    if (saveCsv(csvPath, result)) {
        std::cout << "\nТраектория сохранена в файл: " << csvPath << '\n';
    } else {
        std::cerr << "\nОшибка: не удалось записать файл " << csvPath << '\n';
        return 1;
    }
    return 0;
}

}  // namespace

int main() {
    try {
        return runInteractive();
    } catch (const std::exception& ex) {
        std::cerr << "Ошибка выполнения: " << ex.what() << '\n';
        return 1;
    }
}