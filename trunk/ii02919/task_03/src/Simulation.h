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

/**
 * @brief Запуск симуляции.
 * @param plant объект управления
 * @param pid регулятор
 * @param setpoint задание
 * @param dt шаг
 * @param mode 0 = режим А (по шагам), 1 = режим Б (до |e|<eps)
 * @param n число шагов (для режима А)
 * @param eps порог ошибки (для режима Б)
 * @param maxSteps защита от бесконечного цикла
 * @return вектор отсчётов
 */
std::vector<Sample> runSimulation(Plant& plant, PIDController& pid,
                                  double setpoint, double dt,
                                  int mode, int n, double eps,
                                  int maxSteps = 10000);
