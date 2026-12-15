#pragma once

/**
 * @file PIDController.h
 * @brief Дискретный ПИД-регулятор в рекуррентной форме («алгоритм скорости»).
 *
 * Держит в памяти три последние выборки ошибки и предыдущее управление.
 * Приращение управления считается по классической формуле, после чего
 * результат ограничивается физическим диапазоном [lowerLimit, upperLimit];
 * такое ограничение заодно играет роль простейшего anti-windup.
 */
class PidRegulator
{
private:
    double gainP;
    double gainI;
    double gainD;
    double sample;
    double lowerLimit;
    double upperLimit;
    double memoryOut  = 0;
    double memoryErr1 = 0;
    double memoryErr2 = 0;

public:

    PidRegulator(double gainP, double gainI, double gainD, double sample,
                 double lowerLimit, double upperLimit)
        : gainP(gainP), gainI(gainI), gainD(gainD), sample(sample),
          lowerLimit(lowerLimit), upperLimit(upperLimit)
    {
    }

    /// @brief Один такт регулирования: вернуть управление по заданию и выходу.
    double compute(double target, double measured)
    {
        const double err = target - measured;
        const double delta = gainP * (err - memoryErr1)
                           + gainI * err * sample
                           + (gainD / sample) * (err - 2.0 * memoryErr1 + memoryErr2);
        double out = memoryOut + delta;
        if (out > upperLimit) out = upperLimit;
        else if (out < lowerLimit) out = lowerLimit;
        memoryErr2 = memoryErr1;
        memoryErr1 = err;
        memoryOut = out;
        return out;
    }

    /// @brief Полностью сбросить накопленную память регулятора.
    void clear()
    {
        memoryOut = 0;
        memoryErr1 = 0;
        memoryErr2 = 0;
    }
};
