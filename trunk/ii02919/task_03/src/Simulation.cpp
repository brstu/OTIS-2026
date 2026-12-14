#include "Simulation.h"
#include <cmath>

std::vector<Sample> runSimulation(Plant& plant, PIDController& pid,
                                  double setpoint, double dt,
                                  int mode, int n, double eps,
                                  int maxSteps) {
    std::vector<Sample> out;
    plant.reset();
    pid.reset();

    const int limit = (mode == 0) ? n : maxSteps;
    double y = 0.0;
    double t = 0.0;

    for (int k = 0; k < limit; ++k) {
        const double u = pid.compute(setpoint, y);
        const double e = setpoint - y;
        out.push_back({k, t, setpoint, y, u, e});

        if (mode == 1 && std::fabs(e) < eps && k > 0) break;

        y = plant.step(u);
        t += dt;
    }
    return out;
}
