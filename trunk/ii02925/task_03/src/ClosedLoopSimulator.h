/**
 * @file ClosedLoopSimulator.h
 * @brief Closed-loop feedback simulation engine supporting Mode A and Mode B.
 */

#ifndef OTIS_II02925_TASK03_CLOSED_LOOP_SIMULATOR_H
#define OTIS_II02925_TASK03_CLOSED_LOOP_SIMULATOR_H

#include <cstddef>
#include <ostream>
#include <string>
#include <vector>

#include "ControlPlant.h"
#include "PidRegulator.h"

/**
 * @struct SimulationPoint
 * @brief Single discrete time step snapshot of the closed-loop system.
 */
struct SimulationPoint {
    std::size_t step;      /**< Discrete time index tau. */
    double setpoint;       /**< Desired target temperature w(tau). */
    double outputBefore;   /**< Plant output y(tau) before control update. */
    double outputAfter;    /**< Plant output y(tau + 1) after control update. */
    double error;          /**< Regulation error between setpoint and output. */
    double controlSignal;  /**< Regulator control output u(tau). */
};

/**
 * @struct SimulationSummary
 * @brief Full simulation trajectory and convergence metadata.
 */
struct SimulationSummary {
    std::vector<SimulationPoint> history; /**< Recorded simulation steps. */
    bool converged = false;               /**< True if steady-state tolerance was met in Mode B. */
};

/**
 * @class ClosedLoopSimulator
 * @brief Executes closed-loop PID simulations in fixed-step (Mode A) or tolerance-based (Mode B) regimes.
 */
class ClosedLoopSimulator {
public:
    ClosedLoopSimulator() = delete;

    /**
     * @brief Mode A: simulates the closed-loop system for a fixed number of steps.
     * @param plant Controlled object instance.
     * @param regulator Discrete PID controller instance.
     * @param setpoint Target temperature w.
     * @param steps Number of discrete simulation steps n (strictly positive).
     * @return SimulationSummary containing n recorded points.
     * @throws std::invalid_argument If steps is zero or setpoint is not finite.
     */
    [[nodiscard]] static SimulationSummary runFixedSteps(
        ControlPlant& plant,
        PidRegulator& regulator,
        double setpoint,
        std::size_t steps
    );

    /**
     * @brief Mode B: simulates until absolute error stays within epsilon for consecutive hold steps.
     * @param plant Controlled object instance.
     * @param regulator Discrete PID controller instance.
     * @param setpoint Target temperature w.
     * @param epsilon Allowed absolute steady-state error threshold (strictly positive).
     * @param maxSteps Safety upper bound on iteration count (strictly positive).
     * @param holdSteps Consecutive steps inside tolerance required to confirm settling (strictly positive).
     * @return SimulationSummary with trajectory and convergence status flag.
     * @throws std::invalid_argument If setpoint is non-finite or numerical bounds are invalid.
     */
    [[nodiscard]] static SimulationSummary runUntilSettled(
        ControlPlant& plant,
        PidRegulator& regulator,
        double setpoint,
        double epsilon,
        std::size_t maxSteps = 5000,
        std::size_t holdSteps = 3
    );

    /**
     * @brief Formats simulation history as a structured table to an output stream.
     * @param out Target output stream (e.g., std::cout).
     * @param plantKind Strongly typed identifier of the simulated plant.
     * @param summary Completed simulation summary.
     */
    static void printTable(
        std::ostream& out,
        PlantKind plantKind,
        const SimulationSummary& summary
    );

    /**
     * @brief Exports simulation history to a CSV file for external plotting.
     * @param filePath Destination CSV file path.
     * @param summary Completed simulation summary.
     * @return True on successful write, false if file could not be opened.
     */
    [[nodiscard]] static bool exportCsv(
        const std::string& filePath,
        const SimulationSummary& summary
    );
};

#endif // OTIS_II02925_TASK03_CLOSED_LOOP_SIMULATOR_H