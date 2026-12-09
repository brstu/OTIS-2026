/**
 * @file PidController.cpp
 * @brief Реализация дискретного ПИД-регулятора.
 */
#include "PidController.h"

#include <cmath>
#include <stdexcept>

bool PidController::isValid(const Config& cfg) noexcept {
    const bool finite = std::isfinite(cfg.kp) && std::isfinite(cfg.ki) &&
                        std::isfinite(cfg.kd) && std::isfinite(cfg.dt) &&
                        std::isfinite(cfg.uMin) && std::isfinite(cfg.uMax);
    return finite && cfg.dt > 0.0 && cfg.uMin < cfg.uMax;
}

PidController::PidController(const Config& cfg) : cfg_(cfg) {
    if (!isValid(cfg_)) {
        throw std::invalid_argument(
            "PidController: parameters must be finite, dt > 0 and uMin < uMax");
    }
}

double PidController::step(double w, double y) {
    const double e = w - y;
    if (!std::isfinite(e)) {
        return uPrev_;  // объект разошёлся: держим выход, историю не портим
    }

    const double deltaU = cfg_.kp * (e - ePrev1_)
                        + cfg_.ki * e * cfg_.dt
                        + (cfg_.kd / cfg_.dt) * (e - 2.0 * ePrev1_ + ePrev2_);

    double u = uPrev_ + deltaU;
    if (u > cfg_.uMax) {
        u = cfg_.uMax;
    } else if (u < cfg_.uMin) {
        u = cfg_.uMin;
    }

    ePrev2_ = ePrev1_;
    ePrev1_ = e;
    uPrev_ = u;
    return u;
}

void PidController::reset() noexcept {
    uPrev_ = 0.0;
    ePrev1_ = 0.0;
    ePrev2_ = 0.0;
}
