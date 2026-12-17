/**
 * @file PlantModels.h
 * @brief Mathematical plant models for Variant 8 (Models 1.8, 2.10, and 3.2).
 */

#ifndef OTIS_II02925_TASK03_PLANT_MODELS_H
#define OTIS_II02925_TASK03_PLANT_MODELS_H

#include "ControlPlant.h"

/**
 * @class AutoregressivePlant
 * @brief Linear Model 1.8 discrete second-order autoregressive plant.
 */
class AutoregressivePlant final : public ControlPlant {
private:
    double a1_;
    double a2_;
    double b1_;
    double b2_;
    double initialY_;
    double yCurr_;
    double yPrev_;
    double uPrev_ = 0.0;

public:
    /**
     * @brief Constructs Model 1.8 with specified coefficients.
     * @param a1 Feedback coefficient for y(tau).
     * @param a2 Feedback coefficient for y(tau - 1).
     * @param b1 Input gain for u(tau).
     * @param b2 Input gain for u(tau - 1).
     * @param y0 Initial temperature y(0).
     * @throws std::invalid_argument If any parameter is not finite.
     */
    AutoregressivePlant(double a1, double a2, double b1, double b2, double y0 = 0.0);

    [[nodiscard]] double step(double controlSignal) override;
    [[nodiscard]] double currentOutput() const noexcept override;
    void reset() override;
    [[nodiscard]] std::string_view name() const noexcept override;
    [[nodiscard]] PlantKind kind() const noexcept override;
};

/**
 * @class TanhCubicPlant
 * @brief Non-linear Model 2.10 with hyperbolic tangent feedback and cubic input.
 */
class TanhCubicPlant final : public ControlPlant {
private:
    double coeffA_;
    double coeffB_;
    double initialY_;
    double yCurr_;

public:
    /**
     * @brief Constructs Model 2.10 with specified coefficients.
     * @param coeffA Feedback scaling factor for tanh(y).
     * @param coeffB Cubic input gain for u cubed.
     * @param y0 Initial temperature y(0).
     * @throws std::invalid_argument If any parameter is not finite.
     */
    TanhCubicPlant(double coeffA, double coeffB, double y0 = 0.0);

    [[nodiscard]] double step(double controlSignal) override;
    [[nodiscard]] double currentOutput() const noexcept override;
    void reset() override;
    [[nodiscard]] std::string_view name() const noexcept override;
    [[nodiscard]] PlantKind kind() const noexcept override;
};

/**
 * @class IntegratorPlant
 * @brief Differential Equation Model 3.2 integrated via forward Euler method.
 */
class IntegratorPlant final : public ControlPlant {
private:
    double gainB_;
    double stepDt_;
    double initialY_;
    double yCurr_;

public:
    /**
     * @brief Constructs Model 3.2 with specified parameters.
     * @param gainB Input drive coefficient b.
     * @param stepDt Discrete integration time step dt (strictly positive).
     * @param y0 Initial temperature y(0).
     * @throws std::invalid_argument If parameters are non-finite or dt is non-positive.
     */
    IntegratorPlant(double gainB, double stepDt, double y0 = 0.0);

    [[nodiscard]] double step(double controlSignal) override;
    [[nodiscard]] double currentOutput() const noexcept override;
    void reset() override;
    [[nodiscard]] std::string_view name() const noexcept override;
    [[nodiscard]] PlantKind kind() const noexcept override;
};

#endif // OTIS_II02925_TASK03_PLANT_MODELS_H