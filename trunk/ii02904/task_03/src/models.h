#pragma once

#include <string>

/**
 * @brief Базовый класс объекта управления.
 */
class Model {
public:
    virtual ~Model() = default;

    /** @brief Выполняет один шаг модели. */
    virtual double nextStep(double input) = 0;

    /** @brief Возвращает название модели. */
    virtual std::string name() const = 0;

    /** @brief Сбрасывает внутреннее состояние модели. */
    virtual void reset() = 0;
};

/** @brief Линейная модель 1.4: y(t+1) = a*y(t) + b*(u(t)-u(t-1)). */
class Model14 : public Model {
public:
    Model14(double a, double b, double initialOutput = 0.0);
    double nextStep(double input) override;
    std::string name() const override;
    void reset() override;

private:
    double a_;
    double b_;
    double output_;
    double initialOutput_;
    double previousInput_ = 0.0;
};

/** @brief Нелинейная модель 2.6. */
class Model26 : public Model {
public:
    Model26(double a1, double a2, double b, double initialOutput = 0.0);
    double nextStep(double input) override;
    std::string name() const override;
    void reset() override;

private:
    double a1_;
    double a2_;
    double b_;
    double output_;
    double initialOutput_;
    double previousOutput_ = 0.0;
};

/** @brief Модель 3.8 с интегрированием методом Эйлера. */
class Model38 : public Model {
public:
    Model38(double a1, double a2, double b, double timeStep, double initialOutput = 0.0);
    double nextStep(double input) override;
    std::string name() const override;
    void reset() override;

private:
    double a1_;
    double a2_;
    double b_;
    double timeStep_;
    double output_;
    double initialOutput_;
};
