/**
 * @file Metrics.h
 * @brief Показатели качества переходного процесса.
 */
#pragma once

#include "ControlLoop.h"

/// @brief Показатели качества переходного процесса.
struct StepMetrics {
    double overshootPercent = 0.0;  ///< перерегулирование, % от заданного значения
    double riseTime = 0.0;          ///< время первого достижения 90 % заданного значения, с (NaN, если не достигнуто)
    double settlingTime = 0.0;      ///< время, после которого y остаётся в допуске, с (NaN, если не установился)
    double steadyStateError = 0.0;  ///< |w - y| на последнем шаге
};

/**
 * @brief Вычисляет показатели качества по результату симуляции.
 * @param result результат симуляции (не пустой).
 * @param bandPercent допуск для времени установления, % от заданного значения (по умолчанию 2 %).
 * @throws std::invalid_argument если результат пуст, заданное значение равно нулю
 *         или допуск не положителен.
 */
StepMetrics computeMetrics(const LoopResult& result, double bandPercent = 2.0);
