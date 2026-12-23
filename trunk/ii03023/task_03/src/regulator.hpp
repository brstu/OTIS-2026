/**
 * @file regulator.hpp
 * @brief discrete pid regulator with configurable saturation and anti-windup.
 */

#ifndef REGULATOR_HPP
#define REGULATOR_HPP

using namespace std;

/**
 * @brief tuning coefficients and sampling step for discrete pid.
 */
struct PIDGains {
    double kp; ///< proportional factor
    double ki; ///< integral factor
    double kd; ///< derivative factor
    double dt; ///< sampling interval
};

/**
 * @brief actuator saturation bounds and anti-windup flag.
 */
struct ActuatorBounds {
    double low;         ///< lower output bound
    double high;        ///< upper output bound
    bool anti_windup;   ///< prevent integrator windup during saturation
};

/**
 * @brief discrete incremental pid regulator.
 */
class DiscretePID {
private:
    PIDGains m_gains;         ///< active pid gains
    ActuatorBounds m_bounds;  ///< actuator limits and windup protection
    double m_prevU;           ///< previous control value
    double m_err1;            ///< previous error e[k-1]
    double m_err2;            ///< error e[k-2]

public:
    /**
     * @brief construct regulator with gains and actuator bounds.
     * @param gains pid tuning coefficients.
     * @param bounds actuator limits and anti-windup setting.
     */
    DiscretePID(const PIDGains& gains, const ActuatorBounds& bounds);

    /**
     * @brief compute next control action for target and measured values.
     * @param target desired setpoint w[k].
     * @param actual measured plant output y[k].
     * @return clamped actuator signal u[k].
     */
    double update(double target, double actual);

    /**
     * @brief reset internal history of errors and previous control.
     * @param initial_u initial control value.
     */
    void clearState(double initial_u = 0.0);

    /**
     * @brief update pid gains.
     * @param gains new gains struct.
     */
    void applyGains(const PIDGains& gains);

    /**
     * @brief update actuator bounds and anti-windup setting.
     * @param bounds new bounds struct.
     */
    void applyBounds(const ActuatorBounds& bounds);

    /**
     * @brief get current pid gains.
     * @return gains struct.
     */
    PIDGains gains() const;

    /**
     * @brief get current actuator bounds.
     * @return bounds struct.
     */
    ActuatorBounds bounds() const;

    /**
     * @brief get stored previous control value.
     * @return previous u.
     */
    double lastOutput() const;
};

#endif
