#pragma once
/**
 * @file model_standard.h
 * @brief Базовый абстрактный класс для объекта управления.
 */

 /**
  * @class model_standard
  * @brief Интерфейс динамического объекта.
  */
class model_standard {
public:
    virtual ~model_standard() = default;

    /**
     * @brief Расчет реакции объекта на управляющее воздействие.
     * @param u Сигнал управления.
     * @return Выходная величина объекта y(t).
     */
    virtual double nextStep(double u) = 0;

    /**
     * @brief Сброс состояния объекта к начальным условиям.
     */
    virtual void reset() = 0;
};