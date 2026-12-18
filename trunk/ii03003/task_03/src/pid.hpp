/** @file pid.hpp
 *  @brief Discrete PID controller and closed-loop simulation.
 */
#pragma once
#include "models.hpp"
#include <optional>

/// Proportional, integral and derivative gains.
struct Gains {
    double kp;
    double ki;
    double kd;
};

/// Positional PID with bounded integral and actuator output.
class Pid {
public:
    /// Construct a controller with actuator range [0, 3] and integral range [-10, 10].
    explicit Pid(Gains gains);
    /// Advance by one sample. The first derivative sample is zero.
    double update(double error, double dt);
private:
    Gains gains_;
    double integral_ = 0.0;
    std::optional<double> previousError_;
};

/// Positive epsilon enables tolerance mode. Otherwise steps is the fixed length.
struct Config {
    double reference;
    double dt;
    std::size_t steps;
    std::optional<double> epsilon;
    double initialOutput = 0.0;
    double previousOutput = 0.0;
    double initialInput = 0.0;
    std::size_t inputDelay = 0;
};

/// Sample after step applications. control is the input that produced output.
struct Sample {
    std::size_t step;
    double output;
    double error;
    double control;
    double openLoop;
};

/// Closed-loop samples including the initial state and the final stopping reason.
struct Run {
    std::vector<Sample> samples;
    bool reachedTolerance = false;
};

/// Start both plants from the configured state and compare PID with a constant unit input.
Run regulate(const Model& plant, Gains gains, const Config& config);

