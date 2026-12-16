/**
 * @file main.cpp
 * @brief Точка входа консольного приложения САУ с ПИД-регулятором (ЛР №3, вариант 26).
 * @details Обеспечивает интерактивный выбор объекта управления (Model 1.1, Model 2.8, Model 3.6),
 *          настройку ПИД-регулятора, ввод начального состояния y0, запуск симуляции в Режиме А или Б,
 *          вывод таблицы, экспорт в CSV и визуализацию переходных процессов на едином графике Gnuplot.
 * @author Стельмашук А. К. (ii03024)
 * @date 2026
 */

#include <iostream>
#include <iomanip>
#include <fstream>
#include <memory>
#include <string>
#include <sstream>
#include <limits>
#include <cstdlib>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include "model11.h"
#include "model28.h"
#include "model36.h"
#include "pid_controller.h"
#include "simulator.h"

/**
 * @brief Генерирует скрипт Gnuplot и запускает единое интерактивное окно построения графиков без лишней консоли.
 * @param csvFile Имя входного CSV-файла с результатами симуляции.
 * @param pngFile Имя резервного PNG-файла (сохраняется для совместимости интерфейса).
 * @param titleName Заголовок окна и единого графика (на английском языке).
 */
void plotResults(const std::string& csvFile, const std::string& pngFile, const std::string& titleName) {
    (void)pngFile;
    std::ofstream script("plot_pid.gnu");
    script << "set encoding utf8\n";
    script << "set datafile separator ','\n";
#ifdef _WIN32
    script << "set terminal wxt enhanced title '" << titleName << "' size 1000,600 font 'Arial,11'\n";
#else
    script << "set terminal qt enhanced title '" << titleName << "' size 1000,600 font 'Arial,11'\n";
#endif
    script << "set title '" << titleName << "' font 'Arial,13'\n";
    script << "set grid\n";
    script << "set xlabel 'Time step (tau)'\n";
    script << "set ylabel 'Value'\n";
    script << "plot '" << csvFile << "' skip 1 using 1:3 with lines lw 2 dt 2 lc rgb '#2ca02c' title 'Setpoint w(tau)', \\\n";
    script << "     '" << csvFile << "' skip 1 using 1:4 with lines lw 2 lc rgb '#1f77b4' title 'Output y(tau)', \\\n";
    script << "     '" << csvFile << "' skip 1 using 1:6 with lines lw 2 lc rgb '#d62728' title 'Control u(tau)'\n";
    script.close();

#ifdef _WIN32
    std::string cmdLine = "\"D:\\gnuplot\\bin\\wgnuplot.exe\" -persist plot_pid.gnu";
    STARTUPINFOA si{};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;

    PROCESS_INFORMATION pi{};
    if (CreateProcessA(
            nullptr,
            cmdLine.data(),
            nullptr,
            nullptr,
            FALSE,
            CREATE_NO_WINDOW,
            nullptr,
            nullptr,
            &si,
            &pi)) {
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        std::cout << "Окно графика Gnuplot запущено (скрипт: plot_pid.gnu).\n";
    } else {
        std::string fallbackCmd = "gnuplot -persist plot_pid.gnu";
        if (CreateProcessA(
                nullptr,
                fallbackCmd.data(),
                nullptr,
                nullptr,
                FALSE,
                CREATE_NO_WINDOW,
                nullptr,
                nullptr,
                &si,
                &pi)) {
            CloseHandle(pi.hThread);
            CloseHandle(pi.hProcess);
            std::cout << "Окно графика Gnuplot запущено (скрипт: plot_pid.gnu).\n";
        } else {
            std::cout << "Gnuplot не найден по стандартному пути. Скрипт plot_pid.gnu сохранён для ручного запуска.\n";
        }
    }
#else
    std::string cmd = "gnuplot -persist plot_pid.gnu >/dev/null 2>&1 &";
    int res = std::system(cmd.c_str());
    if (res == 0) {
        std::cout << "Окно графика Gnuplot запущено (скрипт: plot_pid.gnu).\n";
    } else {
        std::cout << "Gnuplot не найден по стандартному пути. Скрипт plot_pid.gnu сохранён для ручного запуска.\n";
    }
#endif
}

/**
 * @brief Главная функция консольного приложения моделирования САУ.
 * @return Код завершения программы (0 — успешное выполнение, 1 — ошибка ввода).
 */
int main() {
#ifdef _WIN32
    SetConsoleCP(65001);
    SetConsoleOutputCP(65001);
#endif

    std::cout << "==========================================================\n";
    std::cout << " ОТИС-2026 | Лабораторная работа №3 (Вариант 26)\n";
    std::cout << " Система автоматического управления с ПИД-регулятором\n";
    std::cout << "==========================================================\n\n";

    std::cout << "Выберите объект управления (Plant):\n";
    std::cout << "1 - Model 1.1 (Линейная система)\n";
    std::cout << "2 - Model 2.8 (Нелинейная система)\n";
    std::cout << "3 - Model 3.6 (Дифференциальная система)\n";
    std::cout << "Ваш выбор: ";
    int modelChoice = 1;
    if (!(std::cin >> modelChoice)) return 1;

    std::unique_ptr<Model> model;
    std::string modelPrefix;
    std::string modelTitle;

    if (modelChoice == 1) {
        double a = 0.85;
        double b = 0.15;
        std::cout << "Введите параметры линейной модели (рекомендуется a=0.85, b=0.15):\n";
        std::cout << "a = "; std::cin >> a;
        std::cout << "b = "; std::cin >> b;
        model = std::make_unique<Model11>(a, b);
        modelPrefix = "Model11";
        modelTitle = "Model 1.1 (Linear System) + PID";
    } else if (modelChoice == 2) {
        double a = 0.4;
        double b = 0.5;
        double c = 0.05;
        std::cout << "Введите параметры нелинейной модели (рекомендуется a=0.4, b=0.5, c=0.05):\n";
        std::cout << "a = "; std::cin >> a;
        std::cout << "b = "; std::cin >> b;
        std::cout << "c = "; std::cin >> c;
        model = std::make_unique<Model28>(a, b, c);
        modelPrefix = "Model28";
        modelTitle = "Model 2.8 (Nonlinear System) + PID";
    } else if (modelChoice == 3) {
        double a = -0.0001;
        double b = 0.5;
        std::cout << "Введите параметры дифференциальной модели (рекомендуется a=-0.0001, b=0.5):\n";
        std::cout << "a = "; std::cin >> a;
        std::cout << "b = "; std::cin >> b;
        model = std::make_unique<Model36>(a, b);
        modelPrefix = "Model36";
        modelTitle = "Model 3.6 (Differential System) + PID";
    } else {
        std::cout << "Ошибка: некорректный выбор модели.\n";
        return 1;
    }

    double kp = 1.2;
    double ki = 2.5;
    double kd = 0.05;
    double u_min = -100.0;
    double u_max = 100.0;
    double dt = 0.1;

    std::cout << "\nНастройка параметров ПИД-регулятора:\n";
    std::cout << "Kp = "; std::cin >> kp;
    std::cout << "Ki = "; std::cin >> ki;
    std::cout << "Kd = "; std::cin >> kd;
    std::cout << "Шаг квантования dt (например 0.1) = "; std::cin >> dt;
    std::cout << "Ограничение управления u_min = "; std::cin >> u_min;
    std::cout << "Ограничение управления u_max = "; std::cin >> u_max;

    PIDController pid(kp, ki, kd, dt, u_min, u_max);

    double setpoint = 50.0;
    std::cout << "\nЗаданное значение температуры (уставка w) = ";
    std::cin >> setpoint;

    double y0 = 0.0;
    std::cout << "Начальное значение выхода объекта y(0) = ";
    std::cin >> y0;

    std::cout << "\nВыберите режим работы симуляции:\n";
    std::cout << "1 - Режим А: фиксированное количество шагов n\n";
    std::cout << "2 - Режим Б: до достижения установившегося режима |e(tau)| <= epsilon\n";
    std::cout << "Ваш выбор: ";
    int modeChoice = 1;
    std::cin >> modeChoice;

    std::vector<SimulationStep> results;
    std::string modeTag;

    if (modeChoice == 1) {
        int steps = 100;
        std::cout << "Количество шагов n = ";
        std::cin >> steps;
        results = Simulator::runFixedSteps(*model, pid, setpoint, steps, dt, y0);
        modeTag = "ModeA";
    } else if (modeChoice == 2) {
        double eps = 0.05;
        std::cout << "Допустимая погрешность epsilon = ";
        std::cin >> eps;
        SteadyStateOptions opts{eps, dt, 5, 5000, y0};
        results = Simulator::runUntilSteadyState(*model, pid, setpoint, opts);
        modeTag = "ModeB";
    } else {
        std::cout << "Ошибка: некорректный режим симуляции.\n";
        return 1;
    }

    std::cout << "\nОбъект управления: " << model->getName() << " (y0 = " << y0 << ")\n";
    std::cout << std::setw(7) << "tau" << " | "
              << std::setw(8) << "t" << " | "
              << std::setw(12) << "w(tau)" << " | "
              << std::setw(12) << "y(tau)" << " | "
              << std::setw(12) << "e(tau)" << " | "
              << std::setw(12) << "u(tau)" << "\n";
    std::cout << std::string(78, '=') << "\n";

    for (const auto& row : results) {
        std::cout << std::setw(7) << row.step << " | "
                  << std::setw(8) << std::fixed << std::setprecision(2) << row.time << " | "
                  << std::setw(12) << std::fixed << std::setprecision(4) << row.setpoint << " | "
                  << std::setw(12) << std::fixed << std::setprecision(4) << row.output << " | "
                  << std::setw(12) << std::fixed << std::setprecision(4) << row.error << " | "
                  << std::setw(12) << std::fixed << std::setprecision(4) << row.control << "\n";
    }

    std::string csvName = modelPrefix + "_PID_" + modeTag + ".csv";
    std::string pngName = modelPrefix + "_PID_" + modeTag + ".png";

    if (Simulator::exportToCSV(csvName, results)) {
        std::cout << "\nДанные экспортированы в таблицу: " << csvName << "\n";
    }

    std::ostringstream fullTitle;
    fullTitle << modelTitle << " (Kp=" << kp << ", Ki=" << ki << ", Kd=" << kd
              << ", w=" << setpoint << ", y0=" << y0 << ")";

    plotResults(csvName, pngName, fullTitle.str());

    std::cout << "\nPress Enter to exit...";
    std::cout.flush();
    std::cin.clear();
    std::cin.ignore((std::numeric_limits<std::streamsize>::max)(), '\n');
    std::cin.get();

    return 0;
}
