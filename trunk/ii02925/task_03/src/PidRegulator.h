/**
 * @file PidRegulator.h
 * @brief Discrete incremental PID controller with actuator saturation (anti-windup).
 */

#ifndef OTIS_II02925_TASK03_PID_REGULATOR_H
#define OTIS_II02925_TASK03_PID_REGULATOR_H

/**
 * @struct DiscretePidGains
 * @brief Equivalent recurrent discrete coefficients q0, q1, q2 for delta_u(k).
 */
struct DiscretePidGains {
    double q0; /**< Weight for current error e(k). */
    double q1; /**< Weight for previous error e(k - 1). */
    double q2; /**< Weight for two-steps-ago error e(k - 2). */
};

/**
 * @class PidRegulator
 * @brief Implements the discrete velocity (incremental) PID control law with anti-windup.
 */
class PidRegulator {
private:
    double kp_;
    double ki_;
    double kd_;
    double dt_;
    double uMin_;
    double uMax_;
    double prevError1_ = 0.0;
    double prevError2_ = 0.0;
    double prevOutput_ = 0.0;

public:
    /**
     * @brief Constructs a discrete PID controller.
     * @param kp Proportional gain Kp.
     * @param ki Integral gain Ki.
     * @param kd Derivative gain Kd.
     * @param dt Sampling period delta_t (strictly positive).
     * @param uMin Lower actuator saturation limit.
     * @param uMax Upper actuator saturation limit (strictly greater than uMin).
     * @throws std::invalid_argument If parameters are non-finite, dt is non-positive, or limits are invalid.
     */
    PidRegulator(
        double kp,
        double ki,
        double kd,
        double dt = 1.0,
        double uMin = -100.0,
        double uMax = 100.0
    );

    /**
     * @brief Computes the next control signal u(tau) from current regulation error.
     * @param error Current regulation error.
     * @return Saturated control signal u(tau) within [uMin, uMax].
     * @throws std::invalid_argument If error is not finite.
     */
    [[nodiscard]] double compute(double error);

    /**
     * @brief Resets stored error history and previous control output to zero.
     */
    void reset() noexcept;

    /**
     * @brief Returns equivalent recurrent coefficients q0, q1, q2.
     * @return DiscretePidGains structure containing q0, q1, q2.
     */
    [[nodiscard]] DiscretePidGains discreteGains() const noexcept;

    /**
     * @brief Returns the last computed control signal u(tau - 1).
     * @return Last control value.
     */
    [[nodiscard]] double lastOutput() const noexcept;
};

#endif // OTIS_II02925_TASK03_PID_REGULATOR_H