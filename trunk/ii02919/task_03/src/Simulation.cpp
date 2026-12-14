#include "Simulation.h"
#include <cmath>

std::vector<Sample> runSimulation(Plant& plant, PIDController& pid,
                                  double setpoint, double dt,
                                  const SimulationOptions& options) {
    std::vector<Sample> out;
    plant.reset();
    pid.reset();

    const int limit = (options.mode == 0) ? options.steps : options.maxSteps;
    double y = 0.0;
    double t = 0.0;

    for (int k = 0; k < limit; ++k) {
        const double u = pid.compute(setpoint, y);
        const double e = setpoint - y;
        out.push_back({k, t, setpoint, y, u, e});

        if (options.mode == 1 && std::fabs(e) < options.tolerance && k > 0) break;

        y = plant.step(u);
        t += dt;
    }
    return out;
}
