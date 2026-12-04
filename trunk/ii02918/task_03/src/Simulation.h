#pragma once

#include <memory>
#include <vector>
#include <string>
#include "DynamicModel.h"
#include "PIDController.h"

/**
 * @file Simulation.h
 * @brief Класс для симуляции системы управления (объект + ПИД-регулятор).
 */

/**
 * @struct SimulationStep
 * @brief Одна строка результатов симуляции.
 */
struct SimulationStep {
    int tau;          ///< Номер шага
    double setpoint;  ///< Желаемое значение (уставка w)
    double output;    ///< Выходная переменная объекта (y)
    double error;     ///< Ошибка регулирования (e)
    double control;   ///< Управляющее воздействие (u)
};

/**
 * @class Simulation
 * @brief Управляет процессом симуляции.
 */
class Simulation {
private:
    std::unique_ptr<DynamicModel> plant;  ///< Объект управления (модель)
    PIDController pid;                    ///< ПИД-регулятор

public:
    /**
     * @brief Конструктор симуляции.
     * @param p Указатель на объект управления
     * @param kp Пропорциональный коэффициент
     * @param ki Интегральный коэффициент
     * @param kd Дифференциальный коэффициент
     * @param t0 Шаг квантования
     */
    Simulation(std::unique_ptr<DynamicModel> p, double kp, double ki, double kd, double t0);

    /**
     * @brief Режим А: моделирование ровно n шагов.
     * @param n Количество шагов
     * @param setpoint Желаемое значение
     * @return Вектор результатов
     */
    std::vector<SimulationStep> runFixed(int n, double setpoint);

    /**
     * @brief Режим Б: моделирование до достижения ошибкой заданного предела.
     * @param epsilon Допустимая ошибка
     * @param setpoint Желаемое значение
     * @param max_steps Максимальное число шагов (защита от бесконечного цикла)
     * @return Вектор результатов
     */
    std::vector<SimulationStep> runUntilSteady(double epsilon, double setpoint, int max_steps = 1000);
};