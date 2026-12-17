/**
 * @file ControlPlant.h
 * @brief Abstract interface for discrete-time controlled objects (plants).
 */

#ifndef OTIS_II02925_TASK03_CONTROL_PLANT_H
#define OTIS_II02925_TASK03_CONTROL_PLANT_H

#include <string_view>

/**
 * @enum PlantKind
 * @brief Identifiers for Variant 8 controlled plant models.
 */
enum class PlantKind {
    Linear18,       /**< Linear autoregressive Model 1.8. */
    NonLinear210,   /**< Non-linear hyperbolic tangent cubic Model 2.10. */
    Differential32  /**< Differential integrator Model 3.2. */
};

/**
 * @class ControlPlant
 * @brief Base abstract class representing a temperature control object.
 */
class ControlPlant {
protected:
    /**
     * @brief Default protected constructor.
     */
    ControlPlant() = default;

public:
    virtual ~ControlPlant() = default;

    ControlPlant(const ControlPlant&) = delete;
    ControlPlant& operator=(const ControlPlant&) = delete;
    ControlPlant(ControlPlant&&) = delete;
    ControlPlant& operator=(ControlPlant&&) = delete;

    /**
     * @brief Advances the plant state by one discrete step.
     * @param controlSignal Control input u(tau) produced by the regulator.
     * @return Updated output temperature y(tau + 1).
     */
    [[nodiscard]] virtual double step(double controlSignal) = 0;

    /**
     * @brief Returns the current output variable y(tau).
     * @return Current plant temperature.
     */
    [[nodiscard]] virtual double currentOutput() const noexcept = 0;

    /**
     * @brief Resets all internal plant states to initial conditions.
     */
    virtual void reset() = 0;

    /**
     * @brief Returns the human-readable plant name.
     * @return String view pointing to a static plant label.
     */
    [[nodiscard]] virtual std::string_view name() const noexcept = 0;

    /**
     * @brief Returns the strongly typed plant kind identifier.
     * @return PlantKind enum value.
     */
    [[nodiscard]] virtual PlantKind kind() const noexcept = 0;
};

#endif // OTIS_II02925_TASK03_CONTROL_PLANT_H