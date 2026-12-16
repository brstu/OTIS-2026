/**
 * @file model11.h
 * @brief Линейная динамическая модель первого порядка (Model 1.1, вариант 26).
 * @details Реализует разностное уравнение линейного объекта управления первого порядка.
 * @author Стельмашук А. К. (ii03024)
 * @date 2026
 */

#ifndef MODEL11_H
#define MODEL11_H

#include "model.h"

/**
 * @class Model11
 * @brief Линейная дискретная модель вида \f$y(\tau+1) = a \cdot y(\tau) + b \cdot u(\tau)\f$.
 */
class Model11 : public Model {
private:
    double a; ///< Коэффициент инерционности объекта при текущем выходе y(t).
    double b; ///< Коэффициент усиления по управляющему воздействию u(t).

public:
    /**
     * @brief Конструктор линейной модели первого порядка.
     * @param a Коэффициент при y(t).
     * @param b Коэффициент при u(t).
     * @param y0 Начальное значение выхода y(0).
     */
    Model11(double a, double b, double y0 = 0.0);

    /**
     * @brief Выполняет один дискретный шаг моделирования линейного объекта.
     * @param u Управляющее воздействие u(t).
     * @param dt Шаг квантования по времени (не используется в разностном шаге).
     * @return Новое значение выхода y(t+1).
     */
    double nextStep(double u, double dt) override;

    /**
     * @brief Возвращает название модели Model 1.1.
     * @return Строка с описанием модели.
     */
    std::string getName() const override;

    /**
     * @brief Сбрасывает состояние модели (выход y устанавливается в y0).
     * @param y0 Начальное значение выхода y(0).
     */
    void reset(double y0 = 0.0) override;
};

#endif // MODEL11_H
