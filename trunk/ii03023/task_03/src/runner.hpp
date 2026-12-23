/**
 * @file runner.hpp
 * @brief closed-loop simulation runner, tabular console printer, and csv writer.
 */

#ifndef RUNNER_HPP
#define RUNNER_HPP

#include <string>
#include "plant_models.hpp"
#include "regulator.hpp"

using namespace std;

/**
 * @brief stopping criterion for closed-loop simulation.
 */
enum class StopRule {
    BY_COUNT = 1,     ///< mode a: fixed step count
    BY_TOLERANCE = 2  ///< mode b: stop when |e| <= tol
};

/**
 * @brief single sample of the closed-loop trajectory.
 */
struct TrajectoryRow {
    int idx;       ///< step number
    double t;      ///< simulation time
    double target; ///< desired setpoint
    double temp;   ///< plant output temperature
    double ctrl;   ///< actuator control signal
    double err;    ///< tracking error
};

/**
 * @brief configuration for a simulation run.
 */
struct RunSettings {
    StopRule rule;   ///< termination mode
    int max_iters;   ///< fixed steps (mode a) or safety cap (mode b)
    double tol;      ///< steady-state tolerance (mode b)
    double target;   ///< target temperature setpoint
    double dt;       ///< sampling interval
};

/**
 * @brief heap-allocated trajectory container.
 */
struct TrajectoryData {
    TrajectoryRow* rows; ///< dynamically allocated array of samples
    int length;          ///< number of valid rows
    bool settled;        ///< true if tolerance criterion was met
};

/**
 * @brief orchestrates closed-loop execution and reporting.
 */
class ControlLoopRunner {
public:
    /**
     * @brief display configuration summary before running simulation.
     * @param settings run configuration.
     * @param plant active plant instance.
     * @param pid active pid regulator.
     * @param params plant parameter bundle.
     */
    static void renderSummary(const RunSettings& settings,
                              const PlantBase* plant,
                              const DiscretePID& pid,
                              const PlantParams& params);

    /**
     * @brief execute closed-loop control simulation.
     * @param plant pointer to controlled plant.
     * @param pid reference to discrete pid regulator.
     * @param settings simulation parameters.
     * @return TrajectoryData with heap-allocated rows (free via release).
     */
    static TrajectoryData execute(PlantBase* plant, DiscretePID& pid, const RunSettings& settings);

    /**
     * @brief release heap memory owned by TrajectoryData.
     * @param data trajectory container to deallocate.
     */
    static void release(TrajectoryData& data);

    /**
     * @brief print formatted utf-8 boxed table of simulation steps.
     * @param data trajectory data.
     * @param plant_name display title of the plant.
     */
    static void renderTable(const TrajectoryData& data, const string& plant_name);

    /**
     * @brief save trajectory data to a csv file.
     * @param data trajectory data.
     * @param file_path destination file path.
     * @param plant_name display title of the plant.
     * @return true if file was written successfully.
     */
    static bool writeCsv(const TrajectoryData& data, const string& file_path, const string& plant_name);
};

#endif
