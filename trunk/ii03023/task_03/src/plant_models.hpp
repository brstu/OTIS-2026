/**
 * @file plant_models.hpp
 * @brief thermal plant abstractions for variant 16 (models 1.6, 2.10, 3.4).
 */

#ifndef PLANT_MODELS_HPP
#define PLANT_MODELS_HPP

#include <string>

using namespace std;

/**
 * @brief identifiers for available thermal plant models.
 */
enum class PlantKind {
    LINEAR_1_6 = 1,     ///< third-order linear discrete plant 1.6
    NONLINEAR_2_10 = 2, ///< hyperbolic tangent nonlinear plant 2.10
    DECAY_3_4 = 3       ///< quadratic self-decay differential plant 3.4
};

/**
 * @brief parameter bundle used to initialize any plant variant.
 */
struct PlantParams {
    double a1;        ///< first-order lag weight (or general 'a')
    double a2;        ///< second-order lag weight for model 1.6
    double a3;        ///< third-order lag weight for model 1.6
    double b;         ///< control input gain
    double step_dt;   ///< euler integration step for model 3.4
    double init_temp; ///< initial output temperature
};

/**
 * @brief abstract interface for discrete-time thermal plants.
 */
class PlantBase {
protected:
    double m_y1; ///< y[k]
    double m_y2; ///< y[k-1]
    double m_y3; ///< y[k-2]

public:
    /**
     * @brief construct base plant with initial output value.
     * @param y0 starting temperature.
     */
    explicit PlantBase(double y0 = 0.0);

    /**
     * @brief virtual destructor.
     */
    virtual ~PlantBase() = default;

    /**
     * @brief compute next plant output for given control action.
     * @param u actuator control signal.
     * @return updated temperature output.
     */
    virtual double advance(double u) = 0;

    /**
     * @brief return display name of the plant.
     * @return plant title string.
     */
    virtual string title() const = 0;

    /**
     * @brief read current plant output.
     * @return current temperature.
     */
    double currentOutput() const;

    /**
     * @brief reset plant memory to a given temperature.
     * @param y0 reset temperature.
     */
    virtual void reinitialize(double y0 = 0.0);
};

/**
 * @brief third-order linear model 1.6: y[k+1] = a1*y[k] + a2*y[k-1] + a3*y[k-2] + b*u[k].
 */
class LinearPlant1_6 : public PlantBase {
private:
    double m_a1; ///< lag-1 coefficient
    double m_a2; ///< lag-2 coefficient
    double m_a3; ///< lag-3 coefficient
    double m_b;  ///< input gain

public:
    /**
     * @brief construct linear plant 1.6.
     * @param a1 lag-1 weight.
     * @param a2 lag-2 weight.
     * @param a3 lag-3 weight.
     * @param b input gain.
     * @param y0 initial temperature.
     */
    LinearPlant1_6(double a1 = 0.5, double a2 = 0.2, double a3 = 0.1, double b = 0.4, double y0 = 0.0);

    /**
     * @brief advance linear third-order system by one step.
     * @param u control signal.
     * @return next output temperature.
     */
    double advance(double u) override;

    /**
     * @brief return "Model 1.6".
     * @return plant title.
     */
    string title() const override;
};

/**
 * @brief nonlinear discrete model 2.10: y[k+1] = a*y[k] + b*tanh(u[k]).
 */
class NonlinearPlant2_10 : public PlantBase {
private:
    double m_a; ///< inertia factor
    double m_b; ///< saturation gain

public:
    /**
     * @brief construct nonlinear plant 2.10.
     * @param a inertia factor.
     * @param b tanh gain.
     * @param y0 initial temperature.
     */
    NonlinearPlant2_10(double a = 0.7, double b = 0.6, double y0 = 0.0);

    /**
     * @brief advance nonlinear tanh plant by one step.
     * @param u control signal.
     * @return next output temperature.
     */
    double advance(double u) override;

    /**
     * @brief return "Model 2.10".
     * @return plant title.
     */
    string title() const override;
};

/**
 * @brief quadratic self-decay model 3.4: dy/dt = -a*y^2, y[k+1] = y[k] + dt*(-a*y[k]^2) + u[k].
 */
class DecayPlant3_4 : public PlantBase {
private:
    double m_a;  ///< decay coefficient
    double m_dt; ///< integration step

public:
    /**
     * @brief construct quadratic decay plant 3.4.
     * @param a decay constant.
     * @param dt euler integration step.
     * @param y0 initial temperature.
     */
    DecayPlant3_4(double a = 0.01, double dt = 0.1, double y0 = 0.0);

    /**
     * @brief advance differential decay model by one step.
     * @param u control signal.
     * @return next output temperature.
     */
    double advance(double u) override;

    /**
     * @brief return "Model 3.4".
     * @return plant title.
     */
    string title() const override;
};

/**
 * @brief allocate a concrete plant instance on the heap.
 * @param kind model selector.
 * @param params parameter bundle.
 * @return heap-allocated PlantBase pointer (caller owns memory).
 */
PlantBase* buildPlant(PlantKind kind, const PlantParams& params);

#endif
