/**
 * @file main.cpp
 * @brief Лабораторная работа №2, вариант 11 (модели 1.1, 2.5, 3.9).
 *
 * Программа расширяет решение лабораторной работы №1:
 *   - добавлен расширенный модуль анализа устойчивости на Z-плоскости
 *     (корни характеристического уравнения, запас устойчивости, отчёт);
 *   - добавлены аналитические формулы установившегося значения и
 *     ступенчатого отклика, которые используются в модульных тестах;
 *   - добавлен режим --stability (только анализ устойчивости);
 *   - фабрика моделей вынесена в отдельный модуль Models.
 *
 * Режимы работы:
 *   - интерактивный (запуск без параметров) — программа сама спрашивает
 *     модель, тип воздействия, количество шагов и все коэффициенты;
 *   - пакетный (с параметрами командной строки) — используется тестами
 *     и для повторяемых расчётов.
 *
 * Примеры запуска:
 *   otis_lab2_ii02922.exe
 *   otis_lab2_ii02922.exe --model 2.5 --signal harmonic --steps 40
 *   otis_lab2_ii02922.exe --model 1.1 --a 1.2 --stability
 */

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include "InputSignal.h"
#include "Models.h"
#include "Simulator.h"
#include "StabilityAnalyzer.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace {

/// Параметры расчёта (общие для интерактивного и пакетного режимов).
struct Options {
    std::string model = "1.1";
    SignalType signal = SignalType::Step;
    int steps = 30;
    double a = 0.8;
    double b = 1.0;
    double dt = 0.1;
    double amplitude = 1.0;
    double omega = 1.0;
    std::string outPath;
    bool stabilityOnly = false;
};

void printUsage() {
    std::cout
        << "Использование: otis_lab2_ii02922 [параметры]\n\n"
        << "Без параметров программа запускается в интерактивном режиме\n"
        << "и запрашивает значения у пользователя.\n\n"
        << "  --interactive           интерактивный режим ввода параметров\n"
        << "  --model <1.1|2.5|3.9>   модель: 1.1 (по умолчанию), 2.5, 3.9\n"
        << "  --signal <step|impulse|harmonic>  входное воздействие\n"
        << "  --steps <N>             количество шагов симуляции (по умолчанию 30)\n"
        << "  --a <число>             коэффициент a (по умолчанию 0.8)\n"
        << "  --b <число>             коэффициент b (по умолчанию 1.0)\n"
        << "  --dt <число>            шаг интегрирования (по умолчанию 0.1)\n"
        << "  --amplitude <число>     амплитуда входного сигнала (по умолчанию 1.0)\n"
        << "  --omega <число>         частота гармонического сигнала (по умолчанию 1.0)\n"
        << "  --out <файл.txt>        сохранить таблицу в текстовый файл\n"
        << "  --stability             только анализ устойчивости, без симуляции\n"
        << "  --help                  показать эту справку\n\n"
        << "Дробные числа можно вводить как с точкой (0.8), так и с запятой (0,8).\n";
}

/// Убрать пробелы и переводы строк по краям строки.
std::string trim(std::string_view text) {
    const std::size_t begin = text.find_first_not_of(" \t\r\n");
    if (begin == std::string_view::npos) {
        return {};
    }
    const std::size_t end = text.find_last_not_of(" \t\r\n");
    return std::string(text.substr(begin, end - begin + 1));
}

/**
 * @brief Подготовить строку для вывода в консоль.
 *
 * Результат собирается только из символов фиксированного разрешённого
 * набора (латиница, цифры, знаки пунктуации); управляющие символы, включая
 * перевод строки и возврат каретки, отбрасываются, а длина ограничивается.
 * Это исключает подмену строк журнала введёнными пользователем данными.
 */
std::string sanitizeForLog(const std::string& text) {
    static constexpr char kAllowed[] =
        "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 "
        "._-/\\:;,+=()[]{}<>!?";
    constexpr std::size_t kMaxLength = 64;
    std::string result;
    result.reserve(text.size());
    for (const char c : text) {
        if (result.size() >= kMaxLength) {
            break;
        }
        for (const char ok : kAllowed) {
            if (c == ok) {
                result.push_back(ok);
                break;
            }
        }
    }
    return result;
}

/// Привести строку к нижнему регистру (для команд и названий).
std::string toLower(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return text;
}

/// Команда выхода из интерактивного режима.
bool isQuitCommand(const std::string& text) {
    const std::string lower = toLower(trim(text));
    return lower == "q" || lower == "quit" || lower == "exit" ||
           lower == "выход";
}

/// Разрешить ввод дробных чисел с запятой: "0,8" -> "0.8".
std::string normalizeNumber(const std::string& text) {
    std::string result = trim(text);
    std::replace(result.begin(), result.end(), ',', '.');
    return result;
}

double toDouble(const std::string& text, const std::string& option) {
    const std::string normalized = normalizeNumber(text);
    try {
        std::size_t pos = 0;
        const double value = std::stod(normalized, &pos);
        if (pos != normalized.size() || !std::isfinite(value)) {
            throw std::invalid_argument("bad number");
        }
        return value;
    } catch (const std::logic_error&) {
        throw std::invalid_argument("Некорректное число для " + option + ": " +
                                    text);
    }
}

int toInt(const std::string& text, const std::string& option) {
    const std::string normalized = trim(text);
    try {
        std::size_t pos = 0;
        const long long value = std::stoll(normalized, &pos);
        if (pos != normalized.size() ||
            value < std::numeric_limits<int>::min() ||
            value > std::numeric_limits<int>::max()) {
            throw std::invalid_argument("bad integer");
        }
        return static_cast<int>(value);
    } catch (const std::logic_error&) {
        throw std::invalid_argument("Некорректное целое для " + option + ": " +
                                    text);
    }
}

/// Число для подсказки "[по умолчанию]".
std::string numberToText(double value) {
    std::ostringstream os;
    os << value;
    return os.str();
}

std::string nextValue(int& index, int argc, char** argv,
                      const std::string& option) {
    if (index + 1 >= argc) {
        throw std::invalid_argument("Для " + option + " не указано значение");
    }
    ++index;
    return argv[index];
}

Options parseOptions(int argc, char** argv) {
    Options opt;
    int i = 1;
    while (i < argc) {
        if (const std::string arg = argv[i]; arg == "--help" || arg == "-h") {
            printUsage();
            std::exit(0);
        } else if (arg == "--model") {
            opt.model = nextValue(i, argc, argv, arg);
        } else if (arg == "--signal") {
            opt.signal = parseSignalType(nextValue(i, argc, argv, arg));
        } else if (arg == "--steps") {
            opt.steps = toInt(nextValue(i, argc, argv, arg), arg);
        } else if (arg == "--a") {
            opt.a = toDouble(nextValue(i, argc, argv, arg), arg);
        } else if (arg == "--b") {
            opt.b = toDouble(nextValue(i, argc, argv, arg), arg);
        } else if (arg == "--dt") {
            opt.dt = toDouble(nextValue(i, argc, argv, arg), arg);
        } else if (arg == "--amplitude") {
            opt.amplitude = toDouble(nextValue(i, argc, argv, arg), arg);
        } else if (arg == "--omega") {
            opt.omega = toDouble(nextValue(i, argc, argv, arg), arg);
        } else if (arg == "--out") {
            opt.outPath = nextValue(i, argc, argv, arg);
        } else if (arg == "--stability") {
            opt.stabilityOnly = true;
        } else {
            throw std::invalid_argument("Неизвестный параметр: " + arg);
        }

        ++i;
    }
    return opt;
}

/// Вернуть обычный формат вывода чисел (после таблицы мог остаться fixed).
void resetNumberFormat() {
    std::cout << std::defaultfloat << std::setprecision(6);
}

void printHeader(const Options& opt, const Model& model,
                 const InputSignal& signal) {
    resetNumberFormat();
    const std::string line(78, '=');
    std::cout << line << "\n";
    std::cout << " Лабораторная работа №2. Вариант 11\n";
    std::cout << " Студент: Савко Никита, группа ИИ-29\n";
    std::cout << " Модель:  " << model.name() << "\n";
    std::cout << " Уравнение: " << model.equation() << "\n";
    std::cout << " Вход:    " << signal.formula() << "\n";
    if (opt.model == model_ids::kModel39) {
        std::cout << " Параметры: b = " << opt.b << ", dt = " << opt.dt
                  << "\n";
    } else {
        std::cout << " Параметры: a = " << opt.a << ", b = " << opt.b
                  << ", dt = " << opt.dt << "\n";
    }
    std::cout << " Амплитуда: A = " << opt.amplitude;
    if (opt.signal == SignalType::Harmonic) {
        std::cout << ", omega = " << opt.omega;
    }
    std::cout << "\n";
    std::cout << " Шагов симуляции: " << opt.steps << "\n";
    std::cout << line << "\n";
}

/// Расширенный анализ устойчивости с печатью корней и запаса.
void printStability(const Model& model) {
    const StabilityReport report = StabilityAnalyzer::analyzeModel(model);
    std::cout << StabilityAnalyzer::formatReport(report, model.name()) << "\n";
}

void printSummary(const std::vector<Sample>& data) {
    double minY = data.front().y;
    double maxY = data.front().y;
    for (const Sample& s : data) {
        if (s.y < minY) minY = s.y;
        if (s.y > maxY) maxY = s.y;
    }
    std::cout << std::fixed << std::setprecision(4);
    std::cout << "Итог: y_min = " << minY << ", y_max = " << maxY
              << ", y(конечное) = " << data.back().y << "\n";
}

/// Один полный расчёт по готовым параметрам.
int runSimulation(const Options& opt) {
    std::unique_ptr<Model> model = makeModel(opt.model, opt.a, opt.b);
    const std::unique_ptr<InputSignal> signal =
        makeSignal(opt.signal, opt.amplitude, opt.omega);

    resetNumberFormat();
    printHeader(opt, *model, *signal);
    printStability(*model);

    if (opt.stabilityOnly) {
        std::cout << "Режим --stability: симуляция не выполняется.\n";
        return 0;
    }

    Simulator simulator(*model, *signal, opt.dt);
    const std::vector<Sample> data = simulator.run(opt.steps);

    Simulator::printTable(std::cout, data);
    printSummary(data);

    // Сравнение с аналитическим установившимся значением для ступеньки.
    if (opt.signal == SignalType::Step) {
        const double steady = model->steadyState(opt.amplitude);
        if (std::isfinite(steady)) {
            std::cout << std::fixed << std::setprecision(4)
                      << "Аналитическое y_уст = " << steady
                      << ", |y(конечное) - y_уст| = "
                      << std::fabs(data.back().y - steady) << "\n";
        }
    }

    if (!opt.outPath.empty()) {
        const std::string safePath = Simulator::safeOutputPath(opt.outPath);
        Simulator::writeTable(safePath, data);
        std::cout << "Таблица сохранена в файл: " << safePath << "\n";
    }
    return 0;
}

// ---------------------------------------------------------------------------
// Интерактивный режим: диалог с пользователем в консоли.
// ---------------------------------------------------------------------------

/// Пользователь прервал ввод (команда q или конец ввода).
struct UserQuit {};

/// Прочитать строку; пустая строка означает значение по умолчанию.
std::string askLine(const std::string& prompt,
                    const std::string& defaultValue = {}) {
    std::cout << prompt;
    if (!defaultValue.empty()) {
        std::cout << " [" << defaultValue << "]";
    }
    std::cout << ": " << std::flush;

    std::string line;
    if (!std::getline(std::cin, line)) {
        std::cout << "\n";
        throw UserQuit{};
    }
    line = trim(line);
    if (isQuitCommand(line)) {
        throw UserQuit{};
    }
    return line.empty() ? defaultValue : line;
}

bool askYesNo(const std::string& prompt, bool defaultValue) {
    const std::string suffix = defaultValue ? " [Y/n]" : " [y/N]";
    for (;;) {
        std::cout << prompt << suffix << ": " << std::flush;
        std::string line;
        if (!std::getline(std::cin, line)) {
            std::cout << "\n";
            throw UserQuit{};
        }
        line = toLower(trim(line));
        if (isQuitCommand(line)) {
            throw UserQuit{};
        }
        if (line.empty()) {
            return defaultValue;
        }
        if (line == "y" || line == "yes" || line == "да" || line == "д" ||
            line == "1") {
            return true;
        }
        if (line == "n" || line == "no" || line == "нет" || line == "н" ||
            line == "0") {
            return false;
        }
        std::cout << "  Пожалуйста, ответьте 'y' (да) или 'n' (нет).\n";
    }
}

double askDouble(const std::string& prompt, double defaultValue) {
    for (;;) {
        const std::string text = askLine(prompt, numberToText(defaultValue));
        try {
            return toDouble(text, prompt);
        } catch (const std::invalid_argument&) {
            std::cout << "  Некорректное число: " << sanitizeForLog(text)
                      << ". Повторите ввод.\n";
        }
    }
}

double askPositiveDouble(const std::string& prompt, double defaultValue) {
    for (;;) {
        if (const double value = askDouble(prompt, defaultValue); value > 0.0) {
            return value;
        }
        std::cout << "  Значение должно быть > 0. Повторите ввод.\n";
    }
}

int askInt(const std::string& prompt, int defaultValue, int minValue,
           int maxValue) {
    for (;;) {
        const std::string text = askLine(prompt, std::to_string(defaultValue));
        try {
            const int value = toInt(text, prompt);
            if (value < minValue || value > maxValue) {
                std::cout << "  Значение должно быть от " << minValue << " до "
                          << maxValue << ". Повторите ввод.\n";
                continue;
            }
            return value;
        } catch (const std::invalid_argument&) {
            std::cout << "  Некорректное целое: " << sanitizeForLog(text)
                      << ". Повторите ввод.\n";
        }
    }
}

std::string askModel() {
    std::cout << "\nМодели объекта управления:\n"
              << "  1) Model 1.1 — линейная инерционная система:\n"
              << "       y[t+1] = a*y[t] + b*u[t]\n"
              << "  2) Model 2.5 — нелинейность «сухое трение»:\n"
              << "       y[t+1] = a*y[t] + b*sign(u[t])*(1 - exp(-|u[t]|))\n"
              << "  3) Model 3.9 — дифференциальное уравнение (метод Эйлера):\n"
              << "       dy/dt = b*tanh(u[t])\n";
    for (;;) {
        const std::string choice =
            toLower(askLine("Выберите модель (1, 2, 3 или 1.1, 2.5, 3.9)",
                            "1.1"));
        if (choice == "1" || choice == "1.1") {
            return "1.1";
        }
        if (choice == "2" || choice == "2.5") {
            return "2.5";
        }
        if (choice == "3" || choice == "3.9") {
            return "3.9";
        }
        std::cout << "  Неизвестная модель: " << sanitizeForLog(choice)
                  << ". Введите 1, 2 или 3.\n";
    }
}

SignalType askSignal() {
    std::cout << "\nТипы входного воздействия:\n"
              << "  1) step     — ступенчатое:    u[t] = A\n"
              << "  2) impulse  — импульсное:     u[0] = A, u[t>0] = 0\n"
              << "  3) harmonic — гармоническое:  u[t] = A*sin(omega*t)\n";
    for (;;) {
        const std::string choice = toLower(
            askLine("Выберите воздействие (1, 2, 3 или step, impulse, harmonic)",
                    "1"));
        if (choice == "1") {
            return SignalType::Step;
        }
        if (choice == "2") {
            return SignalType::Impulse;
        }
        if (choice == "3") {
            return SignalType::Harmonic;
        }
        try {
            return parseSignalType(choice);
        } catch (const std::invalid_argument&) {
            std::cout << "  Неизвестное воздействие: " << sanitizeForLog(choice)
                      << ". Введите 1, 2 или 3.\n";
        }
    }
}

std::string signalTypeName(SignalType type) {
    switch (type) {
        case SignalType::Step:
            return "step (ступенчатое)";
        case SignalType::Impulse:
            return "impulse (импульсное)";
        case SignalType::Harmonic:
            return "harmonic (гармоническое)";
    }
    return "?";
}

/// Отображаемое имя модели: только константные литералы.
const char* modelDisplayName(std::string_view model) {
    if (model == model_ids::kModel11) {
        return "1.1";
    }
    if (model == model_ids::kModel25) {
        return "2.5";
    }
    if (model == model_ids::kModel39) {
        return "3.9";
    }
    return "?";
}

void printReview(const Options& opt) {
    resetNumberFormat();
    const std::string line(60, '-');
    std::cout << "\n" << line << "\n"
              << " Проверьте параметры расчёта:\n"
              << "  модель:       " << modelDisplayName(opt.model) << "\n"
              << "  воздействие:  " << signalTypeName(opt.signal) << "\n";
    if (opt.model != model_ids::kModel39) {
        std::cout << "  a = " << opt.a << "\n";
    }
    std::cout << "  b = " << opt.b << "\n"
              << "  dt = " << opt.dt << "\n"
              << "  шагов n = " << opt.steps << "\n"
              << "  амплитуда A = " << opt.amplitude << "\n";
    if (opt.signal == SignalType::Harmonic) {
        std::cout << "  omega = " << opt.omega << "\n";
    }
    std::cout << "  сохранение в файл: ";
    if (opt.outPath.empty()) {
        std::cout << "нет\n";
    } else {
        std::cout << "да (путь проверяется при сохранении)\n";
    }
    std::cout << line << "\n";
}

/// Полный диалог ввода параметров с подтверждением.
Options gatherInteractiveOptions() {
    for (;;) {
        Options opt;
        std::cout
            << "\n============================================================\n"
            << " Лабораторная работа №2. Вариант 11\n"
            << " Студент: Савко Никита, группа ИИ-29\n"
            << " Интерактивный режим: введите свои значения.\n"
            << " Enter — оставить значение по умолчанию, q — выход.\n"
            << "============================================================\n";

        opt.model = askModel();
        if (opt.model == model_ids::kModel25) {
            opt.a = 0.85;
            opt.b = 1.2;
        } else if (opt.model == model_ids::kModel39) {
            opt.b = 1.0;
        }

        opt.signal = askSignal();
        opt.steps = askInt(
            "\nКоличество шагов симуляции n (от 1 до 1000000)",
            opt.model == model_ids::kModel39 ? 80 : 40, 1, 1000000);

        if (opt.model != model_ids::kModel39) {
            opt.a = askDouble(
                "\nКоэффициент a (модель устойчива при |a| < 1)", opt.a);
        } else {
            std::cout << "\nМодель 3.9 не использует коэффициент a.\n";
        }
        opt.b = askDouble("Коэффициент b", opt.b);
        opt.dt = askPositiveDouble("Шаг интегрирования dt (dt > 0)", opt.dt);
        opt.amplitude =
            askDouble("Амплитуда входного сигнала A", opt.amplitude);
        if (opt.signal == SignalType::Harmonic) {
            opt.omega = askDouble("Частота omega (u[t] = A*sin(omega*t))",
                                  opt.omega);
        }

        if (askYesNo("\nСохранить таблицу в текстовый файл?", false)) {
            opt.outPath = askLine("Имя файла", "result.txt");
        }

        printReview(opt);
        if (askYesNo("Запустить моделирование с этими параметрами?", true)) {
            return opt;
        }
        std::cout << "\nХорошо, введём параметры заново.\n";
    }
}

/// Один расчёт в интерактивном режиме; ошибки не прерывают диалог.
void runInteractiveOnce(const Options& opt) {
    try {
        runSimulation(opt);
    } catch (const SimulationError& e) {
        std::cerr << "\nОшибка расчёта: " << e.what() << "\n";
    } catch (const std::invalid_argument& e) {
        std::cerr << "\nОшибка расчёта: " << e.what() << "\n";
    }
}

int runInteractive() {
    try {
        for (;;) {
            const Options opt = gatherInteractiveOptions();
            runInteractiveOnce(opt);
            if (!askYesNo("\nВыполнить ещё один расчёт?", false)) {
                break;
            }
        }
    } catch (const UserQuit&) {
        std::cout << "\nВыход.\n";
        return 0;
    }
    std::cout << "\nГотово. Модульные тесты запускаются скриптом "
                 "run_tests.bat.\n";
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    if (const bool interactive =
            argc == 1 ||
            (argc == 2 && std::string(argv[1]) == "--interactive");
        interactive) {
        try {
            return runInteractive();
        } catch (const std::exception& e) {
            std::cerr << "Ошибка: " << e.what() << "\n";
            return 1;
        }
    }

    try {
        const Options opt = parseOptions(argc, argv);
        return runSimulation(opt);
    } catch (const std::exception& e) {
        std::cerr << "Ошибка: " << e.what() << "\n\n";
        printUsage();
        return 1;
    }
}
