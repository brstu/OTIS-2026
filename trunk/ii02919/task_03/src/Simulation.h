/**
 * @file Simulation.h
 * @brief Движок симуляции САУ (режимы А и Б).
 */
#pragma once
#include "Plant.h"
#include "PIDController.h"
#include <vector>

/// Одна точка переходного процесса.
struct Sample {
    int step;
    double time;
    double setpoint;
    double output;
    double control;
    double error;
};

/// Parameters controlling the simulation loop.
struct SimulationOptions {
    int mode = 0;
    int steps = 200;
    double tolerance = 0.1;
    int maxSteps = 10000;
};

/**
 * @brief Запуск симуляции.
 * @param plant объект управления
 * @param pid регулятор
 * @param setpoint задание
 * @param dt шаг
 * @param options настройки режима
 * @return вектор отсчётов
 */
std::vector<Sample> runSimulation(Plant& plant, PIDController& pid,
                                  double setpoint, double dt,
                                  const SimulationOptions& options);
