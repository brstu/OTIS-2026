
#pragma once

#include <memory>
#include <vector>

#include "Model.h"
#include "PIDController.h"

/**
 * @file Simulation.h
 * @brief Объявление системы автоматического управления.
 */

/**
 * @struct SimulationResult
 * @brief Результаты одного шага моделирования.
 */
struct SimulationResult {
    int step;
    double time;
    double setpoint;
    double output;
    double error;
    double control;
};

/**
 * @class Simulation
 * @brief Выполняет моделирование системы с ПИД-регулятором.
 */
class Simulation {
private:
    std::unique_ptr<Model> model;
    PIDController controller;
    double dt;
    std::vector<SimulationResult> results;

public:
    Simulation(std::unique_ptr<Model> model,
               PIDController&& controller,
               double dt);

    void runFixedSteps(double setpoint, int steps);

    void runUntilError(double setpoint,
                       double epsilon,
                       int maxSteps);

    const std::vector<SimulationResult>& getResults() const;
};
