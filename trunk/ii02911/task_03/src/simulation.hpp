/**
 * @file simulation.hpp
 * @brief Замкнутая система управления и экспорт результатов.
 */
#pragma once

#include <string>
#include <vector>
#include "Model.h"
#include "pid_controller.hpp"

enum class StopMode {
    FixedSteps = 1,
    ByTolerance = 2
};

struct SimulationSettings {
    StopMode stopMode;
    int maxSteps;
    double tolerance;
    double setpoint;
    double dt;
    double initialY;
};

struct SimulationRow {
    int step;
    double time;
    double setpoint;
    double input;
    double output;
    double error;
};

struct SimulationResult {
    std::vector<SimulationRow> rows;
    bool reachedTolerance;
};

/**
 * @brief Выполняет моделирование выбранной модели из task_01.
 *
 * Модель не копируется и не переписывается: вызывается её calculateNext().
 */
class Simulation {
public:
    static SimulationResult run(
        const Model& model,
        PIDController& controller,
        const SimulationSettings& settings);

    static void release(SimulationResult& result);
    static bool saveCsv(const SimulationResult& result, const std::string& path);
    static void printTable(const SimulationResult& result);
};
