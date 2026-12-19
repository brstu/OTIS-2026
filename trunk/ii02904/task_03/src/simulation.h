#pragma once

#include "models.h"
#include "pid_controller.h"

#include <string>
#include <stdexcept>
#include <vector>

/** @brief Ошибка вычисления или параметров симуляции. */
class SimulationError final : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

/** @brief Режим работы замкнутой системы. */
enum class SimulationMode {
    FixedSteps,
    UntilSettled
};

/** @brief Параметры эксперимента. */
struct SimulationConfig {
    SimulationMode mode = SimulationMode::FixedSteps;
    double setpoint = 25.0;
    double initialOutput = 0.0;
    double initialControl = 0.0;
    double dt = 0.1;
    int fixedSteps = 200;
    int maximumSteps = 10000;
    double epsilon = 0.01;
};

/** @brief Данные одного шага моделирования. */
struct SimulationRow {
    int step;
    double time;
    double setpoint;
    double output;
    double error;
    double control;
};

/** @brief Результат моделирования. */
struct SimulationResult {
    std::vector<SimulationRow> rows;
    bool settled = false;
    int stepsPerformed = 0;
};

/** @brief Запускает замкнутую систему управления. */
SimulationResult runSimulation(Model& model, PIDController& controller,
                               const SimulationConfig& config);

/** @brief Печатает таблицу переходного процесса в консоль. */
void printSimulation(const SimulationResult& result);

/** @brief Экспортирует результаты в CSV-файл. */
bool exportCsv(const SimulationResult& result, const std::string& filename);
