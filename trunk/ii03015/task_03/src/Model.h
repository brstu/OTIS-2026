#pragma once

/**
 * @file Model.h
 * @brief Абстрактный базовый класс управляемого объекта.
 *
 * Объект управления, перенесённый из лабораторной работы №1, обязан уметь
 * по текущей выборке, двум предыдущим выборкам и управляющему воздействию
 * выдать следующее значение выхода. Конкретный закон задают наследники:
 * линейная рекуррентная зависимость, логистическая карта либо ОДУ.
 */
class PlantBase
{
public:

    virtual ~PlantBase() = default;

    /**
     * @brief Вычислить очередную выборку выхода объекта.
     * @param value   текущее значение value(t)
     * @param prev1   предыдущее значение value(t-1)
     * @param prev2   предпредыдущее значение value(t-2)
     * @param control управляющее воздействие control(t)
     * @param step    шаг квантования
     * @return        новое значение value(t+1)
     */
    virtual double advance(double value,
                           double prev1,
                           double prev2,
                           double control,
                           double step) const = 0;

    /// @brief Человекочитаемое наименование объекта управления.
    virtual const char* title() const = 0;
};
