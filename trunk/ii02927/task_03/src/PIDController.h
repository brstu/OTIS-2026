#pragma once

/**
 * @file PIDController.h
 * @brief Discrete PID controller with output saturation and anti-windup.
 */

 /**
  * @class PIDController
  * @brief Implements discrete PID law with saturation.
  */
class PIDController {
private:
    double kp;
    double ki;
    double kd;
    double dt;
    double uMin;
    double uMax;
    double u = 0.0;
    double ePrev = 0.0;
    double ePrev2 = 0.0;
    double integral = 0.0;

public:
    PIDController(double kp_, double ki_, double kd_, double dt_,
        double uMin_ = -100.0, double uMax_ = 100.0)
        : kp(kp_), ki(ki_), kd(kd_), dt(dt_), uMin(uMin_), uMax(uMax_) {
    }

    void reset() {
        u = 0.0;
        ePrev = 0.0;
        ePrev2 = 0.0;
        integral = 0.0;
    }

    double compute(double setpoint, double measured) {
        const double e = setpoint - measured;

        // Proportional + derivative
        const double p = kp * e;
        const double d = kd * (e - 2.0 * ePrev + ePrev2) / dt;

        // Tentative integral update (anti-windup: only if not saturated)
        const double iCandidate = integral + ki * e * dt;
        double next = p + iCandidate + d;

        if (next > uMax) {
            next = uMax;
            // do not accumulate integral further
        }
        else if (next < uMin) {
            next = uMin;
            // do not accumulate integral further
        }
        else {
            integral = iCandidate;
        }

        ePrev2 = ePrev;
        ePrev = e;
        u = next;
        return u;
    }

    double getU() const { return u; }
    double getKp() const { return kp; }
    double getKi() const { return ki; }
    double getKd() const { return kd; }
};