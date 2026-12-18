
#include "models.hpp"
#include "simulation.hpp"
#include "stability.hpp"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <array>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#include <shellapi.h>
#endif

namespace fs = std::filesystem;

// ============================================
// Настройки программы
// ============================================

struct Options {
    std::size_t steps = 40;
    double dt = 0.1;

    fs::path outDir = "results";
    bool openCharts = true;

    double linearA = 0.7;
    double linearB = 0.5;
    std::size_t delay = 2;

    double nonlinearA1 = 0.25;
    double nonlinearA2 = 0.15;
    double nonlinearB = 0.6;

    double odeA = 0.7;
    double odeB = 0.3;
};

// ============================================
// Справка
// ============================================

void printHelp() {
    std::cout
        << "Lab 2, variant 12\n"
        << "Usage: otis_ii03003_task02 [options]\n"
        << "  --steps N         Number of steps (1..100000)\n"
        << "  --dt VALUE        Euler step (>0)\n"
        << "  --out PATH        Output folder\n"
        << "  --linear-a VALUE  Coefficient a of model 1.2\n"
        << "  --linear-b VALUE  Coefficient b of model 1.2\n"
        << "  --delay K         Input delay k of model 1.2\n"
        << "  --nonlinear-a1 V  Coefficient a1 of model 2.6\n"
        << "  --nonlinear-a2 V  Coefficient a2 of model 2.6\n"
        << "  --nonlinear-b V   Coefficient b of model 2.6\n"
        << "  --ode-a VALUE     Coefficient a of model 3.10\n"
        << "  --ode-b VALUE     Coefficient b of model 3.10\n"
        << "  --no-open         Save charts without opening them\n"
        << "  --help            Show help\n";
}

// ============================================
// Преобразование строки в double
// ============================================

double parseDouble(
    const std::string& value,
    const std::string& name
) {
    std::size_t end = 0;

    const double result = std::stod(value, &end);

    if (end != value.size() ||
        !std::isfinite(result)) {

        throw std::invalid_argument(
            "Invalid number for " + name + ": " + value
        );
    }

    return result;
}

// ============================================
// Преобразование строки в целое число
// ============================================

std::size_t parsePositiveInt(
    const std::string& value,
    const std::string& name
) {
    if (value.empty() || value.front() == '-') {
        throw std::invalid_argument(
            "Invalid integer for " + name
        );
    }

    std::size_t end = 0;
    const auto result = std::stoull(value, &end);

    if (end != value.size() ||
        result == 0 ||
        result > 100000) {

        throw std::invalid_argument(
            "Expected integer 1..100000 for " + name
        );
    }

    return static_cast<std::size_t>(result);
}

// ============================================
// Чтение аргументов командной строки
// ============================================

Options parseArgs(int argc, char* argv[]) {
    Options opts;

    int i = 1;
    while (i < argc) {

        const std::string flag = argv[i++];

        if (flag == "--help" || flag == "-h") {
            printHelp();
            std::exit(0);
        }

        if (flag == "--no-open") {
            opts.openCharts = false;
            continue;
        }

        if (i >= argc) {
            throw std::invalid_argument(
                "Missing value for " + flag
            );
        }

        const std::string value = argv[i++];

        if (flag == "--steps")
            opts.steps = parsePositiveInt(value, flag);

        else if (flag == "--delay")
            opts.delay = parsePositiveInt(value, flag);

        else if (flag == "--dt")
            opts.dt = parseDouble(value, flag);

        else if (flag == "--out")
            opts.outDir = value;

        else if (flag == "--linear-a")
            opts.linearA = parseDouble(value, flag);

        else if (flag == "--linear-b")
            opts.linearB = parseDouble(value, flag);

        else if (flag == "--nonlinear-a1")
            opts.nonlinearA1 = parseDouble(value, flag);

        else if (flag == "--nonlinear-a2")
            opts.nonlinearA2 = parseDouble(value, flag);

        else if (flag == "--nonlinear-b")
            opts.nonlinearB = parseDouble(value, flag);

        else if (flag == "--ode-a")
            opts.odeA = parseDouble(value, flag);

        else if (flag == "--ode-b")
            opts.odeB = parseDouble(value, flag);

        else
            throw std::invalid_argument(
                "Unknown option: " + flag
            );
    }

    if (!(opts.dt > 0.0)) {
        throw std::invalid_argument(
            "--dt must be greater than zero"
        );
    }

    return opts;
}

// ============================================
// Удаление пробелов вокруг строки
// ============================================

std::string trim(std::string_view value) {
    const auto first =
        value.find_first_not_of(" \t\r\n");

    if (first == std::string::npos) {
        return "";
    }

    const auto last =
        value.find_last_not_of(" \t\r\n");

    return std::string(value.substr(first, last - first + 1));
}

// ============================================
// Ввод вещественного числа
// ============================================

double askDouble(
    const std::string& label,
    double defaultValue,
    bool positiveOnly = false
) {
    while (true) {

        std::cout << std::defaultfloat
                  << label << " ["
                  << defaultValue << "]: "
                  << std::flush;

        std::string text;

        if (!std::getline(std::cin, text)) {
            throw std::ios_base::failure("Input closed");
        }

        text = trim(text);

        // Пустая строка — стандартное значение
        if (text.empty()) {
            return defaultValue;
        }

        try {
            const double value =
                parseDouble(text, label);

            if (positiveOnly && value <= 0.0) {
                std::cout
                    << "Enter a value greater than zero.\n";
                continue;
            }

            return value;
        }
        catch (const std::invalid_argument&) {
            std::cout
                << "Invalid number. Try again.\n";
        }
        catch (const std::out_of_range&) {
            std::cout
                << "Invalid number. Try again.\n";
        }
    }
}

// ============================================
// Ввод положительного целого числа
// ============================================

std::size_t askPositiveInt(
    const std::string& label,
    std::size_t defaultValue
) {
    while (true) {

        std::cout << label << " ["
                  << defaultValue << "]: "
                  << std::flush;

        std::string text;

        if (!std::getline(std::cin, text)) {
            throw std::ios_base::failure("Input closed");
        }

        text = trim(text);

        if (text.empty()) {
            return defaultValue;
        }

        try {
            return parsePositiveInt(text, label);
        }
        catch (const std::invalid_argument&) {
            std::cout
                << "Enter an integer from 1 to 100000.\n";
        }
        catch (const std::out_of_range&) {
            std::cout
                << "Enter an integer from 1 to 100000.\n";
        }
    }
}

// ============================================
// Выбор таблицы для вывода
// ============================================

int askTableChoice() {
    while (true) {

        std::cout
            << "\nWhich table should be displayed?\n"
            << "  1 - Step\n"
            << "  2 - Impulse\n"
            << "  3 - Harmonic\n"
            << "  4 - All three\n"
            << "  0 - None\n"
            << "Your choice: "
            << std::flush;

        std::string choice;

        if (!std::getline(std::cin, choice)) {
            throw std::ios_base::failure("Input closed");
        }

        choice = trim(choice);

        if (choice.size() == 1 &&
            choice[0] >= '0' &&
            choice[0] <= '4') {

            return choice[0] - '0';
        }

        std::cout
            << "Enter 0, 1, 2, 3 or 4.\n";
    }
}

// ============================================
// Вывод таблицы на экран
// ============================================

void printTable(
    const std::vector<Row>& rows,
    const std::string& signal
) {
    std::cout
        << "\nInput signal: " << signal << '\n'
        << "   tau        u_tau          y_tau       y_tau+1\n"
        << "  ------------------------------------------------\n";

    for (const Row& r : rows) {

        std::cout
            << std::fixed
            << std::setprecision(6)
            << std::setw(6) << r.tau
            << std::setw(13) << r.input
            << std::setw(15) << r.yCurrent
            << std::setw(15) << r.yNext
            << '\n';
    }

    std::cout << std::defaultfloat;
}

// ============================================
// Открытие графика
// ============================================

void openChart(const fs::path& chart) {
    const fs::path absoluteChart = fs::absolute(chart);

    std::cout
        << "Graph saved: "
        << absoluteChart.string()
        << '\n';

#ifdef _WIN32

    const HINSTANCE result = ShellExecuteW(
        nullptr,
        L"open",
        absoluteChart.c_str(),
        nullptr,
        nullptr,
        SW_SHOWNORMAL
    );

    if (reinterpret_cast<std::intptr_t>(result) <= 32) {
        std::cerr
            << "Could not open graph automatically. "
               "Open the SVG manually.\n";
    }

#else

    std::cout
        << "Open the SVG file in a browser to view it.\n";

#endif
}

// ============================================
// Расчёт выбранной модели
// ============================================

void runSelectedModel(
    const Model& model,
    const Options& opts
) {
    std::cout
        << "\n=== " << model.title() << " ===\n";

    // Проверка устойчивости модели 1.2
    if (model.id() == "model_1_2") {
        const auto stability = analyzeLinearStability(opts.linearA);
        std::cout << "Characteristic root z = " << stability.root << '\n';
        if (!stability.asymptoticallyStable) {
            std::cout << "WARNING: Model 1.2 is not "
                         "asymptotically stable (|z| >= 1).\n";
        }
    }

    // Ввод амплитуды
    const double amplitude = askDouble(
        "Input amplitude U",
        1.0
    );

    // Выбор таблицы
    const int tableChoice = askTableChoice();

    // ========================================
    // Расчёт трёх входных сигналов
    // ========================================

    const auto constant = simulate(
        model,
        InputType::Step,
        opts.steps,
        opts.dt,
        0.0,
        amplitude
    );

    const auto impulse = simulate(
        model,
        InputType::Impulse,
        opts.steps,
        opts.dt,
        0.0,
        amplitude
    );

    const auto harmonic = simulate(
        model,
        InputType::Harmonic,
        opts.steps,
        opts.dt,
        0.0,
        amplitude
    );

    // ========================================
    // Вывод выбранной таблицы
    // ========================================

    if (tableChoice == 1 || tableChoice == 4) {
        printTable(constant, "Step");
    }

    if (tableChoice == 2 || tableChoice == 4) {
        printTable(impulse, "Impulse");
    }

    if (tableChoice == 3 || tableChoice == 4) {
        printTable(harmonic, "Harmonic");
    }

    if (tableChoice == 0) {
        std::cout
            << "\nNo table displayed.\n";
    }

    // ========================================
    // Сохранение всех трёх CSV
    // ========================================

    writeCsv(
        opts.outDir / (model.id() + "_step.csv"),
        constant
    );

    writeCsv(
        opts.outDir / (model.id() + "_impulse.csv"),
        impulse
    );

    writeCsv(
        opts.outDir / (model.id() + "_harmonic.csv"),
        harmonic
    );

    // ========================================
    // Два отдельных SVG-графика
    // ========================================

    const fs::path impulseSvg =
        opts.outDir /
        (model.id() + "_impulse.svg");

    const fs::path harmonicSvg =
        opts.outDir /
        (model.id() + "_harmonic.svg");

    // График Impulse
    writeSvg(
        impulseSvg,
        model,
        impulse,
        "Impulse: u(0)=" + std::to_string(amplitude),
        "#e17d30"
    );

    // График Harmonic
    writeSvg(
        harmonicSvg,
        model,
        harmonic,
        "Harmonic: U=" + std::to_string(amplitude)
            + ", u=U*sin(tau)",
        "#19926e"
    );

    std::cout
        << "\nDone: 3 CSV tables and 2 SVG charts for "
        << model.id() << ".\n";

    // Открываем оба графика
    if (opts.openCharts) {
        openChart(impulseSvg);
        openChart(harmonicSvg);
    }
}

// ============================================
// Главная функция программы
// ============================================

void runMenuSelection(std::size_t index, const Options& defaults,
                      std::vector<std::unique_ptr<Model>>& models) {
    constexpr std::array labels{"linear model 1.2", "nonlinear model 2.6", "Euler model 3.10"};
    // Отдельные настройки выбранного запуска
    Options current = defaults;

    try {

        std::cout
            << "\nEnter parameters for "
            << labels.at(index)
            << "\n";

        // Количество шагов
        current.steps = askPositiveInt(
            "Number of steps n",
            current.steps
        );

        // ============================
        // Ввод параметров модели 1.2
        // ============================

        if (index == 0) {

            current.linearA = askDouble(
                "Coefficient a",
                current.linearA
            );

            current.linearB = askDouble(
                "Coefficient b",
                current.linearB
            );

            current.delay = askPositiveInt(
                "Input delay k",
                current.delay
            );

            models.at(index) =
                std::make_unique<DelayedLinearModel>(
                    current.linearA,
                    current.linearB,
                    current.delay
                );
        }

        // ============================
        // Ввод параметров модели 2.6
        // ============================

        else if (index == 1) {

            current.nonlinearA1 = askDouble(
                "Coefficient a1",
                current.nonlinearA1
            );

            current.nonlinearA2 = askDouble(
                "Coefficient a2",
                current.nonlinearA2
            );

            current.nonlinearB = askDouble(
                "Coefficient b",
                current.nonlinearB
            );

            models.at(index) =
                std::make_unique<PolynomialNonlinearModel>(
                    current.nonlinearA1,
                    current.nonlinearA2,
                    current.nonlinearB
                );
        }

        // ============================
        // Ввод параметров модели 3.10
        // ============================

        else {

            current.odeA = askDouble(
                "Coefficient a",
                current.odeA
            );

            current.odeB = askDouble(
                "Coefficient b",
                current.odeB
            );

            current.dt = askDouble(
                "Euler step dt",
                current.dt,
                true
            );

            models.at(index) =
                std::make_unique<OffsetEulerModel>(
                    current.odeA,
                    current.odeB
                );
        }

        // Запуск вычислений
        runSelectedModel(
            *models.at(index),
            current
        );
    }

    catch (const std::invalid_argument& e) {
        std::cerr
            << "Calculation error: "
            << e.what()
            << '\n';
    }
    catch (const std::overflow_error& e) {
        std::cerr
            << "Calculation error: "
            << e.what()
            << '\n';
    }
    catch (const std::ios_base::failure& e) {
        std::cerr
            << "Calculation error: "
            << e.what()
            << '\n';
    }
}

int main(int argc, char* argv[]) {
    try {

        // Начальные настройки
        const Options defaults =
            parseArgs(argc, argv);

        // Создание папки результатов
        fs::create_directories(defaults.outDir);

        // Создание трёх моделей
        std::vector<std::unique_ptr<Model>> models;

        models.push_back(
            std::make_unique<DelayedLinearModel>(
                defaults.linearA,
                defaults.linearB,
                defaults.delay
            )
        );

        models.push_back(
            std::make_unique<PolynomialNonlinearModel>(
                defaults.nonlinearA1,
                defaults.nonlinearA2,
                defaults.nonlinearB
            )
        );

        models.push_back(
            std::make_unique<OffsetEulerModel>(
                defaults.odeA,
                defaults.odeB
            )
        );

        std::cout
            << "Lab 2, variant 12 (ii03003)\n"
            << "Initial conditions: y(-1)=0, y(0)=0.\n";

        // ====================================
        // Главное меню
        // ====================================

        while (true) {

            std::cout
                << "\nChoose a model:\n"
                << "  1 - Model 1.2 (linear input delay)\n"
                << "  2 - Model 2.6 (nonlinear polynomial)\n"
                << "  3 - Model 3.10 (Euler method)\n"
                << "  0 - Exit\n"
                << "Your choice: "
                << std::flush;

            std::string choice;

            if (!std::getline(std::cin, choice)) {
                std::cout
                    << "\nInput closed. Exiting.\n";
                return 0;
            }

            choice = trim(choice);

            // Выход
            if (choice == "0") {
                std::cout << "Goodbye!\n";
                break;
            }

            // Неверный выбор
            if (choice != "1" &&
                choice != "2" &&
                choice != "3") {

                std::cout
                    << "Enter 0, 1, 2 or 3.\n";
                continue;
            }

            // Перевод выбора в индекс массива
            const auto index =
                static_cast<std::size_t>(
                    choice[0] - '1'
                );

            runMenuSelection(index, defaults, models);
        }

        return 0;
    }

    catch (const std::exception& e) {
        std::cerr
            << "ERROR: " << e.what()
            << '\n';

        return 1;
    }
}
