#pragma once

#include "models.hpp"

#include <cstddef>
#include <optional>
#include <vector>

namespace otis3 {

/// Parallel PID coefficients used in the incremental discrete equation.
struct Gains {
    double kp; ///< Proportional gain.
    double ki; ///< Integral gain.
    double kd; ///< Derivative gain.
};

/// Inclusive limits of the actuator signal.
struct Limits {
    double lower; ///< Minimum allowed actuator signal.
    double upper; ///< Maximum allowed actuator signal.
};

/// Values immediately before step zero.
struct History {
    double control = 0; ///< u[-1].
    double previousError = 0; ///< e[-1].
    double olderError = 0; ///< e[-2].
};

/// Computes bounded control from the current and two preceding errors.
class Pid {
public:
    /// Starts a new regulator with the specified signal history.
    Pid(Gains gains, double dt, Limits limits, History history = {});

    /// Advances the regulator by one sampling interval and returns the applied input.
    double update(double error);

private:
    Gains gains_;
    double dt_;
    Limits limits_;
    double previousError_ = 0;
    double olderError_ = 0;
    double previousControl_ = 0;
};

/// Settings for one closed-loop run. A tolerance enables mode B.
struct Settings {
    double target; ///< Constant setpoint g.
    double initial; ///< Initial plant output y[0].
    double dt; ///< Sampling interval.
    std::size_t maxSteps; ///< Number of steps in mode A or upper bound in mode B.
    std::optional<double> tolerance; ///< Absolute error band in mode B.
};

/// Explains why the simulation stopped.
enum class StopReason {
    fixedSteps,         ///< Mode A completed the requested number of steps.
    toleranceReached,   ///< Mode B reached the requested absolute error.
    stepLimit           ///< Mode B used all steps while still outside tolerance.
};

/// Samples from a completed run. output[0] is the initial state.
/// control[k] is applied between output[k] and output[k + 1].
struct Trace {
    std::vector<double> output; ///< Initial state and every subsequent state.
    std::vector<double> control; ///< Applied control for each transition.
    StopReason reason; ///< Termination criterion that matched.
};

/// Starts from settings.initial and runs a fresh copy of the supplied regulator.
Trace simulate(const otis::Model& plant, Pid regulator, const Settings& settings,
               std::vector<double> inputs = {});

/// Returns the initial state and the outputs for the same plant under a constant input.
std::vector<double> simulateOpenLoop(const otis::Model& plant, double initial,
                                     double input, std::size_t steps,
                                     std::vector<double> inputs = {});

/// Observed properties of a trace over the simulated interval.
struct Metrics {
    double finalError; ///< Absolute error at the last sample.
    double overshoot; ///< Peak distance beyond the setpoint in the direction of the step.
    std::optional<std::size_t> firstInBand; ///< First sample in the tolerance band.
    std::optional<std::size_t> stayedInBandFrom; ///< Start of the final uninterrupted interval in the band.
};

/// Measures error and overshoot, and finds the first and lasting entries into the band.
Metrics measure(const Trace& trace, double target, double tolerance);

} // namespace otis3
