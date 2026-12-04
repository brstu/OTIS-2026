#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <locale>
#include <string>

#ifdef _WIN32
#include <windows.h>
#endif

#include "diff_eq_3_9.h"
#include "input_signal.h"
#include "linear_model_1_9.h"
#include "model.h"
#include "nonlinear_model_2_9.h"
#include "stability_analyzer.h"

namespace {
void printAnalysisReport(double a1, double a2, double a3, bool stable) {
    std::cout << "\n===============================================\n"
              << "=== АНАЛИЗ УСТОЙЧИВОСТИ СИСТЕМЫ ===\n"
              << "===============================================\n"
              << std::fixed << std::setprecision(6)
              << "Коэффициенты: a1 = " << a1
              << ", a2 = " << a2
              << ", a3 = " << a3 << '\n'
              << "-----------------------------------------------\n";

    if (stable) {
        std::cout << "[OK] Система устойчива. Корни характеристического "
                     "уравнения находятся внутри единичной окружности "
                     "Z-плоскости.\n";
    } else {
        std::cout << "!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!\n"
                  << "[ВНИМАНИЕ] Система НЕУСТОЙЧИВА! Корни выходят за "
                     "пределы единичной окружности (|z| > 1). Процесс "
                     "будет расходящимся.\n"
                  << "!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!\n";
    }
    std::cout << "===============================================\n\n";
}

bool simulate(Model& model, SignalType signalType, int steps,
              const std::string& filename, double& finalOutput,
              bool unstable = false) {
    std::ofstream csv(filename);
    if (!csv) {
        std::cerr << "Ошибка: не удалось создать файл " << filename << '\n';
        return false;
    }

    csv << "step,u,y\n";
    std::cout << "===============================================\n"
              << "=== РЕЗУЛЬТАТЫ СИМУЛЯЦИИ ===\n"
              << "===============================================\n"
              << std::left << std::setw(8) << "Шаг"
              << std::setw(14) << "Вход (u)"
              << "Выход (y)\n"
              << "-----------------------------------------------\n";

    model.reset();
    for (int step = 0; step < steps; ++step) {
        const double input = inputSignal(signalType, step);
        const double output = model.step(input);
        finalOutput = output;
        csv << step << ',' << input << ',' << output << '\n';
        std::cout << std::left << std::setw(8) << step
                  << std::setw(14) << input << output << '\n';
    }

    std::cout << "-----------------------------------------------\n"
              << "Симуляция завершена.\n";
    if (unstable) {
        std::cout << "Итоговое значение y(t) = " << finalOutput
                  << " (система разошлась)\n";
    }
    std::cout << "===============================================\n";
    return true;
}

bool readValue(const char* prompt, double& value) {
    std::cout << prompt;
    return static_cast<bool>(std::cin >> value);
}

bool readValue(const char* prompt, int& value) {
    std::cout << prompt;
    return static_cast<bool>(std::cin >> value);
}
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
#endif
    std::setlocale(LC_NUMERIC, "C");

    int choice = 0;
    int steps = 0;
    int signalChoice = 0;
    std::cout << "1 - Линейная модель 1.9\n"
              << "2 - Нелинейная модель 2.9\n"
              << "3 - Дифференциальное уравнение 3.9\n"
              << "Ваш выбор: ";
    if (!(std::cin >> choice)) {
        std::cerr << "Ошибка: некорректный выбор модели\n";
        return EXIT_FAILURE;
    }
    if (!readValue("Количество шагов: ", steps)
        || steps <= 0) {
        std::cerr << "Ошибка: количество шагов должно быть положительным\n";
        return EXIT_FAILURE;
    }
    std::cout << "0 - ступенчатый, 1 - импульсный, 2 - гармонический\n"
              << "Тип сигнала: ";
    if (!(std::cin >> signalChoice) || signalChoice < 0 || signalChoice > 2) {
        std::cerr << "Ошибка: тип сигнала должен быть от 0 до 2\n";
        return EXIT_FAILURE;
    }

    const SignalType signalType = static_cast<SignalType>(signalChoice);
    if (choice == 1) {
        double a1 = 0.0;
        double a2 = 0.0;
        double a3 = 0.0;
        double b1 = 0.0;
        if (!readValue("a1: ", a1) || !readValue("a2: ", a2)
            || !readValue("a3: ", a3) || !readValue("b1: ", b1)) {
            std::cerr << "Ошибка: некорректные коэффициенты\n";
            return EXIT_FAILURE;
        }
        const bool stable = StabilityAnalyzer::isStable(a1, a2, a3);
        printAnalysisReport(a1, a2, a3, stable);
        LinearModel1_9 model(a1, a2, a3, b1);
        double finalOutput = 0.0;
        if (!simulate(model, signalType, steps, "out_linear_result.csv",
                      finalOutput, !stable)) {
            return EXIT_FAILURE;
        }
    } else if (choice == 2) {
        double a = 0.0;
        double b = 0.0;
        if (!readValue("a: ", a) || !readValue("b: ", b)) {
            std::cerr << "Ошибка: некорректные коэффициенты\n";
            return EXIT_FAILURE;
        }
        NonlinearModel2_9 model(a, b);
        double finalOutput = 0.0;
        if (!simulate(model, signalType, steps, "out_nonlinear_result.csv",
                      finalOutput)) {
            return EXIT_FAILURE;
        }
    } else if (choice == 3) {
        double b = 0.0;
        double dt = 0.0;
        if (!readValue("b: ", b) || !readValue("dt: ", dt)) {
            std::cerr << "Ошибка: некорректные коэффициенты\n";
            return EXIT_FAILURE;
        }
        DiffEq3_9 model(b, dt);
        double finalOutput = 0.0;
        if (!simulate(model, signalType, steps, "out_diffeq_result.csv",
                      finalOutput)) {
            return EXIT_FAILURE;
        }
    } else {
        std::cerr << "Ошибка: неизвестная модель\n";
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
