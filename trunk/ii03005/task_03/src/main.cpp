/** @file main.cpp
 *  @brief Настройка эксперимента, вывод таблицы и открытие графика.
 */
/** @mainpage Управление температурой. Вариант 24
 *
 * @section start Быстрый запуск
 * Запустите run.bat из task_03. Нажмите Enter на каждом вопросе, чтобы
 * нагреть объект 1.8 от 0 до 60 °C за 30 тактов моделирования.
 * Для сборки с тестами и обновлением этой документации запустите run_all.bat.
 *
 * @section stages Порядок расчёта
 * 1. thermal::makePlant создаёт объект ЛР №1 и проверяет его полюса средствами ЛР №2.
 * 2. thermal::Experiment задаёт температуру, число шагов и при необходимости допуск.
 * 3. thermal::simulate передаёт ошибку в thermal::IncrementalPid и возвращает
 *    последовательность измерений thermal::Reading, начиная с нулевого шага.
 * 4. thermal::drawChart строит две кривые по тем же данным, что записаны в results.csv.
 *
 * @section example Модель 1.8 при уставке 60 °C
 * На 14-м шаге температура впервые попадает в полосу ±0,1 °C.
 * К 30-му шагу мощность нагревателя близка к 36 %.
 * @image html m1_60.svg "Синий — температура, красный — мощность" width=90%
 */
#include "Chart.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string_view>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shellapi.h>
#endif

namespace {
using namespace thermal;

/// Читает число в заданном диапазоне. Enter оставляет предложенное значение.
template<class T>
T ask(const char* prompt, T preset, T minimum, T maximum) {
    for (;;) {
        std::cout << prompt << " [" << preset << "]: ";
        std::string line;
        if (!std::getline(std::cin, line) || line.empty()) {
            return preset;
        }
        std::replace(line.begin(), line.end(), ',', '.');
        std::istringstream input(line);
        T value{};
        if (char extra{}; (input >> value) && !(input >> extra) &&
                          value >= minimum && value <= maximum) {
            return value;
        }
        std::cout << "Введите число от " << minimum << " до " << maximum << ".\n";
    }
}

/// Выбирает режим и соответствующий критерий остановки.
Experiment settings() {
    const auto target = ask("Заданная температура, °C", 60.0, 0.0, 1000.0);
    std::cout << "1 — А: заданное число шагов   2 — Б: до попадания в допуск\n";
    if (ask("Режим", 1, 1, 2) == 1) {
        return {target, ask("Число шагов", 30, 1, 10000), std::nullopt};
    }
    const auto tolerance = ask("Допуск, °C", 0.1, 1e-9, 1000.0);
    return {target, ask("Предел шагов", 500, 1, 10000), tolerance};
}

/// Печатает строки таблицы и записывает их без потери точности в CSV.
void printResults(const std::vector<Reading>& rows, double dt, const Experiment& cfg) {
    std::ofstream file;
    file.exceptions(std::ios::failbit | std::ios::badbit);
    file.open("results.csv");
    file << "step,time_s,target_C,u_percent,y_C,error_C\n" << std::setprecision(17);
    std::cout << "\n   Шаг | Время, с | Задано, °C |      u, % |      y, °C | Ошибка, °C\n"
              << std::string(68, '-') << '\n' << std::fixed;
    for (std::size_t k = 0; k < rows.size(); ++k) {
        const auto& r = rows[k];
        const double time = static_cast<double>(k) * dt;
        std::cout << std::setw(6) << k << " | " << std::setprecision(1)
                  << std::setw(8) << time << " | " << std::setprecision(4)
                  << std::setw(10) << cfg.target << " | " << std::setw(9) << r.power
                  << " | " << std::setw(10) << r.temperature << " | "
                  << std::setw(10) << r.error << '\n';
        file << k << ',' << time << ',' << cfg.target << ',' << r.power << ','
             << r.temperature << ',' << r.error << '\n';
    }
    file.close();
    std::cout << "Выполнено шагов: " << rows.size()-1 << ". ";
    if (cfg.epsilon.has_value()) {
        std::cout << (std::abs(rows.back().error) <= *cfg.epsilon
            ? "Температура в допуске." : "Достигнут предел шагов, допуск не достигнут.");
    }
    std::cout << "\nДанные: results.csv   График: plot.svg\n" << std::flush;
}

/// Открывает готовый SVG через системную программу просмотра.
bool openChart() {
#ifdef _WIN32
    const auto result = ShellExecuteW(nullptr, L"open", L"plot.svg", nullptr, nullptr, SW_SHOWNORMAL);
    return reinterpret_cast<INT_PTR>(result) > 32;
#elif defined(__APPLE__)
    return std::system("open plot.svg") == 0;
#else
    return std::system("xdg-open plot.svg") == 0;
#endif
}
} // namespace

/// Точка входа. Ключ --no-open оставляет построенный график на диске без открытия.
int main(int argc, char** argv) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    try {
        std::cout << "ПИД-регулятор  /  Вариант 24     Enter — значение в скобках\n"
                  << "1 — 1.8 (линейная)   2 — 2.3 (зона нечувствительности)   3 — 3.3 (Эйлер)\n";
        const auto choice = ask("Объект", 1, 1, 3);
        constexpr std::array kinds{DynamicModelKind::Linear18,
            DynamicModelKind::DeadZone23, DynamicModelKind::Euler33};
        const auto start = ask("Начальная температура, °C", 0.0, 0.0, 1000.0);
        auto plant = makePlant(kinds.at(static_cast<std::size_t>(choice - 1)), start);
        std::cout << "Объект без регулятора: " << plant.stability.explanation << '\n';
        const auto cfg = settings();
        const thermal::Gains gains{ask("Kp", plant.tuning.kp, 0.0, 1000.0),
                                   ask("Ki", plant.tuning.ki, 0.0, 1000.0),
                                   ask("Kd", plant.tuning.kd, 0.0, 1000.0)};
        const auto rows = thermal::simulate(plant, gains, cfg);
        std::ofstream plot;
        plot.exceptions(std::ios::failbit | std::ios::badbit);
        plot.open("plot.svg");
        thermal::drawChart(plot, plant, cfg.target, rows);
        plot.close();
        printResults(rows, plant.dt, cfg);
        if (!(argc > 1 && std::string_view(argv[1]) == "--no-open") && !openChart()) {
            std::cerr << "Не удалось открыть график. Откройте plot.svg в браузере.\n";
        }
    } catch (const std::exception& e) {
        std::cerr << "Ошибка: " << e.what() << '\n';
        return 1;
    }
}
