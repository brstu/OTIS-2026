#include "pid.hpp"

#include <algorithm>

namespace pidlab {

PidController::PidController(const PidParams& params) : params_(params) {}

double PidController::compute(double error) {
    const double du = params_.kp * (error - e1_) + params_.ki * error * params_.dt +
                      params_.kd / params_.dt * (error - 2.0 * e1_ + e2_);
    u_ = std::clamp(u_ + du, params_.uMin, params_.uMax);
    e2_ = e1_;
    e1_ = error;
    return u_;
}

void PidController::reset() {
    u_ = 0.0;
    e1_ = 0.0;
    e2_ = 0.0;
}

}  // namespace pidlab
