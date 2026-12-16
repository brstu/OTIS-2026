/**
 * @file Plant.h
 * @brief Объект управления (Plant): обёртка над математическими моделями из ЛР №1.
 */
#pragma once

#include <memory>
#include <string>

#include "models.h"

/**
 * @brief Интерфейс объекта управления.
 *
 * Объект хранит своё состояние (выход y и два предыдущих входа для запаздывания),
 * поэтому цикл управления работает только с методами step() и output().
 */
class IPlant {
public:
    virtual ~IPlant() = default;

    /// @return текущее значение регулируемой величины y(k) (например, температуры).
    virtual double output() const = 0;

    /**
     * @brief Выполняет один шаг модели.
     * @param u управляющее воздействие u(k).
     * @return новое значение выхода y(k+1).
     */
    virtual double step(double u) = 0;

    /// @brief Возвращает объект в начальное состояние.
    virtual void reset() = 0;

    /// @return название модели.
    virtual std::string name() const = 0;
};

/**
 * @brief Объект управления на основе модели из ЛР №1 (класс Model).
 *
 * Выход на следующем шаге: y(k+1) = model.next(y(k), u(k), u(k-2), dt) + inputGain * u(k).
 *
 * Слагаемое inputGain*u(k) нужно для модели 3.4: в ЛР №1 она вообще не зависит от u,
 * поэтому регулировать её было бы невозможно. Для неё принимается
 * dy/dt = -a*y^2 + u, то есть inputGain = dt. Для остальных моделей inputGain = 0.
 */
class ModelPlant : public IPlant {
public:
    /**
     * @param model модель (владение передаётся объекту).
     * @param dt шаг дискретизации.
     * @param initialOutput начальное значение выхода.
     * @param inputGain добавка inputGain*u к выходу модели.
     * @throws std::invalid_argument если model пуст, dt <= 0 или числа не конечны.
     */
    ModelPlant(std::unique_ptr<Model> model, double dt,
               double initialOutput = 0.0, double inputGain = 0.0);

    double output() const override;
    double step(double u) override;
    void reset() override;
    std::string name() const override;

private:
    std::unique_ptr<Model> model_;
    double dt_;
    double initialOutput_;
    double inputGain_;
    double output_;
    double previousInput_ = 0.0;       ///< u(k-1)
    double previousInputDelay_ = 0.0;  ///< u(k-2)
};

/**
 * @brief Линейная модель 1.10: y(k+1) = a1*y(k) + b1*u(k) + b2*u(k-2).
 * @param a1 коэффициент при выходе.
 * @param b1 коэффициент при входе.
 * @param b2 коэффициент при входе с запаздыванием на 2 шага.
 * @param dt шаг дискретизации.
 * @param initialOutput начальное значение выхода.
 */
std::unique_ptr<IPlant> makeLinearPlant(double a1, double b1, double b2,
                                        double dt, double initialOutput = 0.0);

/**
 * @brief Нелинейная модель 2.2: y(k+1) = a*y(k) + b*sat(u(k)), sat ограничивает u в [uMin; uMax].
 */
std::unique_ptr<IPlant> makeSaturationPlant(double a, double b, double uMin, double uMax,
                                            double dt, double initialOutput = 0.0);

/**
 * @brief Дифференциальная модель 3.4 (метод Эйлера): y(k+1) = y(k) - dt*a*y(k)^2 + dt*u(k).
 */
std::unique_ptr<IPlant> makeDifferentialPlant(double a, double dt, double initialOutput = 0.0);
