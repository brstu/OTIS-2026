/**
 * @file model36.h
 * @brief Модель на основе обыкновенного дифференциального уравнения (Model 3.6, вариант 26).
 * @details Описывает систему с кубической нелинейностью и численным интегрированием методом Эйлера.
 * @author Стельмашук А. К. (ii03024)
 * @date 2026
 */

#ifndef MODEL36_H
#define MODEL36_H

#include "model.h"

/**
 * @class Model36
 * @brief Дифференциальная модель \f$\frac{dy}{dt} = a \cdot y^3 + b \cdot u\f$,
 *        интегрируемая явным методом Эйлера с шагом \f$\Delta t\f$.
 */
class Model36 : public Model {
private:
    double a; ///< Коэффициент кубической нелинейности при \f$y^3\f$.
    double b; ///< Коэффициент усиления входного воздействия u.

public:
    /**
     * @brief Конструктор дифференциальной модели Model 3.6.
     * @param a Коэффициент при \f$y^3\f$.
     * @param b Коэффициент при u.
     * @param y0 Начальное значение выхода y(0).
     */
    Model36(double a, double b, double y0 = 0.0);

    /**
     * @brief Выполняет шаг численного интегрирования методом Эйлера.
     * @param u Управляющее воздействие на текущем шаге.
     * @param dt Шаг интегрирования по времени.
     * @return Новое значение выхода y(t+dt).
     */
    double nextStep(double u, double dt) override;

    /**
     * @brief Возвращает название модели Model 3.6.
     * @return Строка с описанием модели.
     */
    std::string getName() const override;

    /**
     * @brief Сбрасывает выходное значение модели в y0.
     * @param y0 Начальное значение выхода y(0).
     */
    void reset(double y0 = 0.0) override;
};

#endif // MODEL36_H
