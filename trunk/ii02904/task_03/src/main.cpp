#include "models.h"
#include "pid_controller.h"
#include "simulation.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>

namespace {
class Task3Error final : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

using IniValues = std::map<std::string, std::string, std::less<>>;

struct AppSettings {
    std::unique_ptr<Model> model;
    SimulationConfig simulation;
    double kp;
    double ki;
    double kd;
    double minimumOutput;
    double maximumOutput;
};

std::string trim(std::string_view value)
{
    constexpr std::string_view whitespace = " \t\r\n";
    const auto first = value.find_first_not_of(whitespace);
    if (first == std::string::npos) {
        return {};
    }
    const auto last = value.find_last_not_of(whitespace);
    return std::string(value.substr(first, last - first + 1));
}

IniValues readIni(const std::string& filename)
{
    std::ifstream file(filename);
    if (!file) {
        throw Task3Error("Не удалось открыть файл конфигурации: " + filename);
    }

    IniValues values;
    std::string section;
    std::string line;
    std::size_t lineNumber = 0;
    while (std::getline(file, line)) {
        ++lineNumber;
        line = trim(line);
        if (line.empty() || line[0] == '#' || line[0] == ';') {
            continue;
        }
        if (line.front() == '[' && line.back() == ']') {
            section = trim(std::string_view(line).substr(1, line.size() - 2));
            if (section.empty()) {
                throw Task3Error("Пустая секция в конфигурации, строка "
                                 + std::to_string(lineNumber));
            }
            continue;
        }

        const auto separator = line.find('=');
        if (section.empty() || separator == std::string::npos) {
            throw Task3Error("Некорректная запись в конфигурации, строка "
                             + std::to_string(lineNumber));
        }

        const std::string key = trim(std::string_view(line).substr(0, separator));
        const std::string value = trim(std::string_view(line).substr(separator + 1));
        if (key.empty() || value.empty()) {
            throw Task3Error("Пустой ключ или значение в конфигурации, строка "
                             + std::to_string(lineNumber));
        }
        const std::string fullKey = section + "." + key;
        if (!values.try_emplace(fullKey, value).second) {
            throw Task3Error("Повторный параметр в конфигурации: " + fullKey);
        }
    }
    return values;
}

double iniNumber(const IniValues& values, const std::string& key)
{
    const auto found = values.find(key);
    if (found == values.end()) {
        throw Task3Error("В конфигурации отсутствует параметр: " + key);
    }

    std::size_t parsedLength = 0;
    double value = 0.0;
    try {
        value = std::stod(found->second, &parsedLength);
    } catch (const std::invalid_argument&) {
        throw Task3Error("Некорректное числовое значение параметра: " + key);
    } catch (const std::out_of_range&) {
        throw Task3Error("Некорректное числовое значение параметра: " + key);
    }
    if (parsedLength != found->second.size() || !std::isfinite(value)) {
        throw Task3Error("Некорректное числовое значение параметра: " + key);
    }
    return value;
}

int iniInteger(const IniValues& values, const std::string& key)
{
    const double value = iniNumber(values, key);
    if (value < 1.0 || value > 100000.0 || std::floor(value) != value) {
        throw Task3Error("Параметр должен быть целым числом от 1 до 100000: " + key);
    }
    return static_cast<int>(value);
}

AppSettings readSettings(const std::string& filename)
{
    const IniValues values = readIni(filename);
    const int modelChoice = iniInteger(values, "simulation.model");
    const double initialOutput = iniNumber(values, "simulation.initial_output");

    AppSettings settings;
    if (modelChoice == 1) {
        settings.model = std::make_unique<Model14>(
            iniNumber(values, "model14.a"),
            iniNumber(values, "model14.b"),
            initialOutput);
    } else if (modelChoice == 2) {
        settings.model = std::make_unique<Model26>(
            iniNumber(values, "model26.a1"),
            iniNumber(values, "model26.a2"),
            iniNumber(values, "model26.b"),
            initialOutput);
    } else if (modelChoice == 3) {
        settings.model = std::make_unique<Model38>(
            iniNumber(values, "model38.a1"),
            iniNumber(values, "model38.a2"),
            iniNumber(values, "model38.b"),
            iniNumber(values, "model38.dt"),
            initialOutput);
    } else {
        throw Task3Error("Параметр simulation.model должен быть от 1 до 3.");
    }

    settings.simulation.setpoint = iniNumber(values, "simulation.setpoint");
    settings.simulation.initialOutput = initialOutput;
    settings.simulation.initialControl = iniNumber(values, "simulation.initial_control");
    settings.simulation.dt = iniNumber(values, "simulation.dt");
    settings.kp = iniNumber(values, "pid.kp");
    settings.ki = iniNumber(values, "pid.ki");
    settings.kd = iniNumber(values, "pid.kd");
    settings.minimumOutput = iniNumber(values, "pid.minimum");
    settings.maximumOutput = iniNumber(values, "pid.maximum");

    const auto mode = values.find("mode.type");
    if (mode == values.end()) {
        throw Task3Error("В конфигурации отсутствует параметр: mode.type");
    }
    if (mode->second == "fixed_steps") {
        settings.simulation.mode = SimulationMode::FixedSteps;
        settings.simulation.fixedSteps = iniInteger(values, "mode.fixed_steps");
    } else if (mode->second == "until_settled") {
        settings.simulation.mode = SimulationMode::UntilSettled;
        settings.simulation.epsilon = iniNumber(values, "mode.epsilon");
        settings.simulation.maximumSteps = iniInteger(values, "mode.maximum_steps");
    } else {
        throw Task3Error(
            "mode.type должен быть fixed_steps или until_settled.");
    }
    return settings;
}

double readNumber(const std::string& prompt)
{
    std::string value;
    while (true) {
        std::cout << prompt;
        if (!std::getline(std::cin, value)) {
            throw Task3Error("Ввод завершён.");
        }
        std::replace(value.begin(), value.end(), ',', '.');
        try {
            std::size_t parsedLength = 0;
            const double number = std::stod(value, &parsedLength);
            if (parsedLength == value.size() && std::isfinite(number)) {
                return number;
            }
        } catch (const std::invalid_argument&) {
            std::cout << "Введите корректное конечное число.\n";
            continue;
        } catch (const std::out_of_range&) {
            std::cout << "Число вне допустимого диапазона.\n";
            continue;
        }
        std::cout << "Введите корректное конечное число.\n";
    }
}

int readInt(const std::string& prompt, int minimum, int maximum)
{
    while (true) {
        if (const double number = readNumber(prompt);
            std::floor(number) == number && number >= minimum && number <= maximum) {
            return static_cast<int>(number);
        }
        std::cout << "Допустимый диапазон: " << minimum << ".." << maximum << ".\n";
    }
}

AppSettings readInteractiveSettings()
{
    std::cout << "Лабораторная работа 3. ПИД-регулятор, вариант 4\n";
    const double initialOutput = readNumber("Начальное значение выхода y0: ");
    std::cout << "1 - Модель 1.4\n2 - Модель 2.6\n3 - Модель 3.8\n";
    const int modelChoice = readInt("Модель: ", 1, 3);

    AppSettings settings;
    if (modelChoice == 1) {
        const double a = readNumber("a = ");
        const double b = readNumber("b = ");
        settings.model = std::make_unique<Model14>(a, b, initialOutput);
    } else if (modelChoice == 2) {
        const double a1 = readNumber("a1 = ");
        const double a2 = readNumber("a2 = ");
        const double b = readNumber("b = ");
        settings.model = std::make_unique<Model26>(a1, a2, b, initialOutput);
    } else {
        const double a1 = readNumber("a1 = ");
        const double a2 = readNumber("a2 = ");
        const double b = readNumber("b = ");
        const double modelTimeStep = readNumber("Шаг модели dt = ");
        settings.model = std::make_unique<Model38>(
            a1, a2, b, modelTimeStep, initialOutput);
    }

    settings.simulation.setpoint = readNumber("Заданная температура: ");
    settings.simulation.initialOutput = initialOutput;
    settings.simulation.initialControl = readNumber("Начальное управляющее воздействие u0: ");
    settings.kp = readNumber("Kp: ");
    settings.ki = readNumber("Ki: ");
    settings.kd = readNumber("Kd: ");
    settings.minimumOutput = readNumber("Минимальное управляющее воздействие: ");
    settings.maximumOutput = readNumber("Максимальное управляющее воздействие: ");
    settings.simulation.dt = readNumber("Шаг квантования dt: ");

    std::cout << "Режим: 1 - фиксированное число шагов, 2 - до установления\n";
    if (readInt("Выбор: ", 1, 2) == 1) {
        settings.simulation.mode = SimulationMode::FixedSteps;
        settings.simulation.fixedSteps = readInt("Количество шагов: ", 1, 100000);
    } else {
        settings.simulation.mode = SimulationMode::UntilSettled;
        settings.simulation.epsilon = readNumber("epsilon: ");
        settings.simulation.maximumSteps = readInt("Максимум шагов: ", 1, 100000);
    }
    return settings;
}

int execute(AppSettings& settings)
{
    PIDController controller(settings.kp, settings.ki, settings.kd,
                             settings.minimumOutput, settings.maximumOutput);
    const SimulationResult result =
        runSimulation(*settings.model, controller, settings.simulation);
    printSimulation(result);
    if (!exportCsv(result, "doc/results.csv")) {
        throw Task3Error("Не удалось записать doc/results.csv.");
    }
    std::cout << "Результаты сохранены в doc/results.csv\n";
    return 0;
}
}

int main(int argc, char* argv[])
{
    try {
        if (argc == 3 && std::string(argv[1]) == "--config") {
            AppSettings settings = readSettings(argv[2]);
            return execute(settings);
        }
        if (argc != 1) {
            std::cerr << "Использование: ii02904_task_03 [--config файл.ini]\n";
            return 2;
        }

        AppSettings settings = readInteractiveSettings();
        return execute(settings);
    } catch (const std::exception& error) {
        std::cerr << "Ошибка: " << error.what() << '\n';
        return 1;
    }
}
