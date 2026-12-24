/**
 * @file Model.hpp
 * @brief Объекты управления (Plant) из лабораторной работы №1, вариант 10.
 *
 * Вариант 10: модели 1.10 (линейная с запаздыванием), 2.2 (нелинейная с
 * насыщением) и 3.4 (дифференциальное уравнение, метод Эйлера).
 */
#pragma once

#include <algorithm>
#include <memory>
#include <string>

/**
 * @brief Базовый класс объекта управления.
 *
 * Хранит текущее значение выходной величины y и умеет вычислять
 * следующее значение по входу u (шаблонный метод nextStep()).
 */
class Model {
public:
    /** @param y0 Начальное значение выхода (например, температуры). */
    explicit Model(double y0 = 0.0) : y0_(y0), y_(y0) {}
    virtual ~Model() = default;

    /**
     * @brief Сделать один шаг модели.
     * @param u Управляющее воздействие на текущем шаге.
     * @return Новое значение выхода y(τ+1).
     */
    double nextStep(double u) {
        y_ = computeNext(u);
        return y_;
    }

    /** @brief Имя модели (используется в именах файлов и таблицах). */
    virtual std::string name() const = 0;

    /** @brief Вернуть модель в начальное состояние. */
    virtual void reset() { y_ = y0_; }

    /** @brief Текущее значение выхода y(τ). */
    double y() const { return y_; }
    /** @brief Начальное значение выхода. */
    double y0() const { return y0_; }

private:
    virtual double computeNext(double u) = 0;

    double y0_;
    double y_;
};

/**
 * @brief Модель 1.10: y(τ+1) = a1·y(τ) + b1·u(τ) + b2·u(τ-2).
 *
 * Линейная модель с запаздыванием по управлению на два такта.
 */
class DistributedControlModel : public Model {
public:
    DistributedControlModel(double a1, double b1, double b2, double y0 = 0.0,
                            double u1 = 0.0, double u2 = 0.0)
        : Model(y0), a1_(a1), b1_(b1), b2_(b2),
          u1Start_(u1), u2Start_(u2), uPrev1_(u1), uPrev2_(u2) {}

    std::string name() const override { return "Model_1_10_DistributedControl"; }

    void reset() override {
        Model::reset();
        uPrev1_ = u1Start_;
        uPrev2_ = u2Start_;
    }

private:
    double computeNext(double u) override {
        const double uDelayed = uPrev2_;   // u(τ-2)
        uPrev2_ = uPrev1_;
        uPrev1_ = u;
        return a1_ * y() + b1_ * u + b2_ * uDelayed;
    }

    double a1_;
    double b1_;
    double b2_;
    double u1Start_;   ///< Начальное значение u(-1).
    double u2Start_;   ///< Начальное значение u(-2).
    double uPrev1_;    ///< u(τ-1)
    double uPrev2_;    ///< u(τ-2)
};

/**
 * @brief Модель 2.2: y(τ+1) = a·y(τ) + b·sat(u(τ)).
 *
 * Нелинейность — насыщение исполнительного механизма в диапазоне [uMin, uMax].
 */
class SaturationModel : public Model {
public:
    SaturationModel(double a, double b, double uMin, double uMax, double y0 = 0.0)
        : Model(y0), a_(a), b_(b), uMin_(uMin), uMax_(uMax) {}

    std::string name() const override { return "Model_2_2_Saturation"; }

private:
    double computeNext(double u) override {
        return a_ * y() + b_ * std::clamp(u, uMin_, uMax_);
    }

    double a_;
    double b_;
    double uMin_;
    double uMax_;
};

/**
 * @brief Модель 3.4: dy/dt = -a·y² + u (метод Эйлера с шагом h).
 *
 * В ЛР №1 уравнение было автономным (dy/dt = -a·y²). Для работы под ПИД-регулятором
 * добавлено управляющее воздействие u; при u = 0 модель совпадает с ЛР №1.
 */
class QuadraticDecayModel : public Model {
public:
    QuadraticDecayModel(double a, double h, double y0)
        : Model(y0), a_(a), h_(h) {}

    std::string name() const override { return "Model_3_4_QuadraticDecay"; }

    /** @brief Точное решение автономного уравнения (u = 0): y0 / (1 + a·y0·t). */
    double exact(double t) const { return y0() / (1.0 + a_ * y0() * t); }
    /** @brief Шаг интегрирования h. */
    double h() const { return h_; }

private:
    double computeNext(double u) override {
        const double cur = y();
        return cur + h_ * (-a_ * cur * cur + u);
    }

    double a_;
    double h_;
};

/** @brief Параметры математических моделей. */
struct PlantParameters {
    double a1 = 0.7;   ///< Модель 1: коэффициент при y(t).
    double b1 = 0.5;   ///< Модель 1: коэффициент при u(t).
    double b2 = 0.3;   ///< Модель 1: коэффициент при u(t-2).
    double a = 0.8;    ///< Модель 2: коэффициент объекта.
    double a3 = 0.01; ///< Модель 3: коэффициент квадратичного затухания.
    double b = 0.5;    ///< Модель 2: коэффициент при sat(u).
    double h = 0.1;    ///< Модель 3: шаг интегрирования.
    double y0 = 0.0;   ///< Начальное значение выхода.
    double u1 = 0.0;     ///< Начальное управление u(-1).
    double u2 = 0.0;     ///< Начальное управление u(-2), модель 1.
    double modelUMin = 0.0; ///< Предел насыщения модели 2.
    double modelUMax = 50.0;///< Предел насыщения модели 2.
};

/** @brief Параметры объекта и рекомендуемые пределы привода. */
struct PlantConfig {
    std::unique_ptr<Model> model;
    double uMin = 0.0;
    double uMax = 100.0;
};

/**
 * @brief Создать объект управления по номеру с пользовательскими параметрами.
 */
inline PlantConfig makePlant(int id, const PlantParameters& p = PlantParameters{}) {
    PlantConfig cfg;
    switch (id) {
        case 1:
            cfg.model = std::make_unique<DistributedControlModel>(
                p.a1, p.b1, p.b2, p.y0, p.u1, p.u2);
            cfg.uMin = 0.0; cfg.uMax = 100.0;
            break;
        case 2:
            cfg.model = std::make_unique<SaturationModel>(
                p.a, p.b, p.modelUMin, p.modelUMax, p.y0);
            cfg.uMin = p.modelUMin; cfg.uMax = p.modelUMax;
            break;
        case 3:
            cfg.model = std::make_unique<QuadraticDecayModel>(p.a3, p.h, p.y0);
            cfg.uMin = 0.0; cfg.uMax = 100.0;
            break;
        default:
            break;
    }
    return cfg;
}
