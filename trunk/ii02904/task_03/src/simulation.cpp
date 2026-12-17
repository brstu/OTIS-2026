#include "simulation.h"

#include <cstddef>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>

namespace {
std::size_t visibleLength(const std::string& value)
{
    std::size_t length = 0;
    for (const char character : value) {
        const auto byte = static_cast<std::byte>(
            static_cast<unsigned char>(character));
        if ((std::to_integer<unsigned char>(byte) & 0xC0) != 0x80) {
            ++length;
        }
    }
    return length;
}

void printCell(const std::string& value, int width, bool rightAligned,
               bool utf8 = false)
{
    const std::size_t length = utf8 ? visibleLength(value) : value.size();
    const std::size_t padding = length < static_cast<std::size_t>(width)
        ? static_cast<std::size_t>(width) - length
        : 0;
    if (rightAligned) {
        std::cout << std::string(padding, ' ');
    }
    std::cout << value;
    if (!rightAligned) {
        std::cout << std::string(padding, ' ');
    }
}

std::string formatNumber(double value)
{
    std::ostringstream formatted;
    formatted << std::fixed << std::setprecision(3) << value;
    return formatted.str();
}

void validate(const SimulationConfig& config)
{
    if (!std::isfinite(config.setpoint) ||
        !std::isfinite(config.initialOutput) ||
        !std::isfinite(config.initialControl) ||
        !std::isfinite(config.dt) ||
        !std::isfinite(config.epsilon)) {
        throw std::invalid_argument("Параметры симуляции должны быть конечными числами.");
    }
    if (config.dt <= 0.0) {
        throw std::invalid_argument("Шаг dt должен быть положительным.");
    }
    if (config.mode == SimulationMode::FixedSteps && config.fixedSteps <= 0) {
        throw std::invalid_argument("Число шагов должно быть положительным.");
    }
    if (config.mode == SimulationMode::UntilSettled &&
        (config.maximumSteps <= 0 || config.epsilon <= 0.0)) {
        throw std::invalid_argument("Максимум шагов и epsilon должны быть положительными.");
    }
}
}

SimulationResult runSimulation(Model& model, PIDController& controller,
                               const SimulationConfig& config)
{
    validate(config);

    SimulationResult result;
    model.reset();
    controller.reset(config.initialControl);

    double output = config.initialOutput;
    double error = config.setpoint - output;
    result.rows.push_back({
        0, 0.0, config.setpoint, output, error, config.initialControl
    });

    if (config.mode == SimulationMode::UntilSettled &&
        std::abs(error) <= config.epsilon) {
        result.settled = true;
        return result;
    }

    const int limit = config.mode == SimulationMode::FixedSteps
        ? config.fixedSteps
        : config.maximumSteps;

    for (int step = 1; step <= limit; ++step) {
        const double control = controller.calculate(error, config.dt);
        output = model.nextStep(control);
        if (!std::isfinite(output)) {
            throw SimulationError("Модель вернула нечисловое состояние.");
        }

        error = config.setpoint - output;
        result.rows.push_back({
            step, step * config.dt, config.setpoint,
            output, error, control
        });
        result.stepsPerformed = step;

        if (config.mode == SimulationMode::UntilSettled &&
            std::abs(error) <= config.epsilon) {
            result.settled = true;
            break;
        }
    }
    return result;
}

void printSimulation(const SimulationResult& result)
{
    constexpr int stepWidth = 10;
    constexpr int setpointWidth = 18;
    constexpr int outputWidth = 18;
    constexpr int errorWidth = 18;
    constexpr int controlWidth = 24;
    constexpr int tableWidth =
        stepWidth + setpointWidth + outputWidth + errorWidth + controlWidth;
    const auto printBorder = [] {
        std::cout << '+'
                  << std::string(stepWidth, '-') << '+'
                  << std::string(setpointWidth, '-') << '+'
                  << std::string(outputWidth, '-') << '+'
                  << std::string(errorWidth, '-') << '+'
                  << std::string(controlWidth, '-') << "+\n";
    };
    const auto printNumberCell = [](const std::string& value, int width) {
        printCell(value, width - 1, true);
        std::cout << ' ';
    };

    std::cout << '\n';
    printBorder();
    std::cout << '|';
    printCell(" РЕЗУЛЬТАТЫ СИМУЛЯЦИИ", tableWidth, false, true);
    std::cout << "|\n";
    printBorder();
    std::cout << '|';
    printCell(" Шаг", stepWidth, false, true);
    std::cout << '|';
    printCell(" Уставка", setpointWidth, false, true);
    std::cout << '|';
    printCell(" Выход (y)", outputWidth, false, true);
    std::cout << '|';
    printCell(" Ошибка (e)", errorWidth, false, true);
    std::cout << '|';
    printCell(" Управление (u)", controlWidth, false, true);
    std::cout << "|\n";
    printBorder();
    for (const SimulationRow& row : result.rows) {
        std::cout << '|';
        printNumberCell(std::to_string(row.step), stepWidth);
        std::cout << '|';
        printNumberCell(formatNumber(row.setpoint), setpointWidth);
        std::cout << '|';
        printNumberCell(formatNumber(row.output), outputWidth);
        std::cout << '|';
        printNumberCell(formatNumber(row.error), errorWidth);
        std::cout << '|';
        printNumberCell(formatNumber(row.control), controlWidth);
        std::cout << "|\n";
    }
    printBorder();
    std::cout << "Выполнено шагов: " << result.stepsPerformed
              << " | Установившийся режим: "
              << (result.settled ? "достигнут" : "не достигнут") << '\n';
}

bool exportCsv(const SimulationResult& result, const std::string& filename)
{
    std::ofstream file(filename);
    if (!file) {
        return false;
    }

    file << "step,time,setpoint,output,error,control\n";
    file << std::fixed << std::setprecision(10);
    for (const SimulationRow& row : result.rows) {
        file << row.step << ','
             << row.time << ','
             << row.setpoint << ','
             << row.output << ','
             << row.error << ','
             << row.control << '\n';
    }
    return true;
}
