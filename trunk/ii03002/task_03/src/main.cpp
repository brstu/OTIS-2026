/** @file main.cpp
 *  @brief Выбор опыта, экспорт таблицы и автоматический запуск графика.
 */
#include "Control.h"
#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#ifdef _WIN32
#include <filesystem>
#include <process.h>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace {
/// Пользователь прервал ввод параметров опыта.
class InputInterrupted final : public std::runtime_error {
public:
    InputInterrupted() : std::runtime_error("Ввод прерван") {}
};

/// Не удалось запустить построение графика или завершить его без ошибок.
class PlotError final : public std::runtime_error {
public:
    PlotError() : std::runtime_error("Не удалось построить график. Проверьте Python и matplotlib.") {}
};

/// Читает число с проверкой диапазона. Enter оставляет исходную настройку.
template<class T>
T ask(const char* prompt, T fallback, T low, T high) {
    for (;;) {
        std::cout << prompt << " [" << fallback << "] > ";
        std::string line;
        if (!std::getline(std::cin, line)) {
            throw InputInterrupted{};
        }
        if (line.empty()) return fallback;
        std::replace(line.begin(), line.end(), ',', '.');
        std::istringstream in(line);
        T value{};
        if (char extra{}; (in >> value) && !(in >> extra) && value >= low && value <= high) {
            return value;
        }
        std::cout << "Введите число от " << low << " до " << high << ".\n";
    }
}

/// Формирует набор параметров для одного опыта.
pid::Experiment configure() {
    std::cout << "Enter оставляет значение в квадратных скобках.\n"
              << "1 — линейная 1.9, 2 — нелинейная 2.1, 3 — уравнение 3.3\n";
    const auto p = static_cast<pid::Plant>(ask("Модель", 1, 1, 3));
    const double target = ask("Уставка, °C", 80.0, 0.01, 100.0);
    pid::Experiment e{p, pid::preset(p), target, 10000, {}};
    if (ask("Режим (1 — А, число шагов, 2 — Б, по точности)", 1, 1, 2) == 1) {
        e.steps = ask("Число шагов", 80, 1, pid::maxSteps);
    } else {
        e.epsilon = ask("Допуск, °C", std::min(0.5, target / 10), 0.000001, target * 0.999999);
    }
    auto& g = e.gains;
    std::cout << "Kp = " << g.kp << ", Ki = " << g.ki << ", Kd = " << g.kd << '\n';
    if (ask("Настройка (1 — готовая, 2 — вручную)", 1, 1, 2) == 2) {
        g.kp = ask("Kp", g.kp, 0.0, 1000.0);
        g.ki = ask("Ki", g.ki, 0.0, 1000.0);
        g.kd = ask("Kd", g.kd, 0.0, 1000.0);
    }
    return e;
}

/// Запускает Python напрямую, без командного интерпретатора.
#if !defined(_WIN32) || !defined(PID_PYTHON)
// execl заменяет процесс, а при невозможности запуска выбрасывается исключение.
[[noreturn]]
#endif
void plot() {
#ifdef PID_PYTHON
#ifdef _WIN32
    const auto python = std::filesystem::u8path(PID_PYTHON).wstring();
    const auto script = std::filesystem::u8path(PID_PLOT).wstring();
    if (_wspawnl(_P_WAIT, python.c_str(), (L"\"" + python + L"\"").c_str(),
                 (L"\"" + script + L"\"").c_str(), static_cast<const wchar_t*>(nullptr)) == 0) return;
#else
    execl(PID_PYTHON, PID_PYTHON, PID_PLOT, static_cast<char*>(nullptr));
#endif
#endif
    throw PlotError{};
}
} // namespace

/// По умолчанию программа показывает график. Ключ --csv-only нужен для серии опытов.
int main(int argc, char** argv) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    const bool csvOnly = argc == 2 && std::string(argv[1]) == "--csv-only";
    int status = 0;
    try {
        const bool demo = argc == 2 && std::string(argv[1]) == "--demo";
        if (argc > 1 && !demo && !csvOnly) {
            throw std::invalid_argument("Допустимы --demo или --csv-only");
        }
        const auto p = pid::Plant::linear;
        const auto e = demo ? pid::Experiment{p, pid::preset(p), 80, 80, {}} : configure();
        const auto result = pid::simulate(e);
        if (!csvOnly) {
            std::cout << "\nРезультаты расчёта для модели " << pid::label(e.plant) << '\n';
            pid::writeTable(std::cout, e, result);
        }
        std::ofstream out("results.csv");
        out.exceptions(std::ios::failbit | std::ios::badbit);
        pid::writeCsv(out, e, result);
        out.close();
        const auto& last = result.samples.back();
        std::cout << "\nМодель " << pid::label(e.plant) << "  |  шаг " << last.k
                  << "  |  y = " << last.temperature << " °C  |  e = "
                  << e.target - last.temperature << " °C\n";
        if (e.epsilon.has_value()) {
            std::cout << (result.settled ? "Допуск выдержан.\n" : "Достигнут предел шагов. Допуск не выдержан.\n");
        }
        std::cout << "Таблица сохранена в results.csv\n" << std::flush;
        if (!csvOnly) plot();
    } catch (const std::exception& ex) {
        std::cerr << "Ошибка: " << ex.what() << '\n';
        status = 1;
    }
#ifdef _WIN32
    // При запуске через BAT за паузу отвечает сам сценарий.
    DWORD mode{};
    if (!csvOnly && !std::getenv("PID_BATCH") && GetConsoleMode(GetStdHandle(STD_INPUT_HANDLE), &mode)) {
        std::cout << "\nНажмите Enter для выхода..." << std::flush;
        std::cin.get();
    }
#endif
    return status;
}
