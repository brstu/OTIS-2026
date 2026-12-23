/**
 * @file regulator.cpp
 * @brief implementation of discrete incremental pid regulator.
 */

#include "regulator.hpp"

using namespace std;

DiscretePID::DiscretePID(const PIDGains& gains, const ActuatorBounds& bounds)
    : m_gains(gains), m_bounds(bounds), m_prevU(0.0), m_err1(0.0), m_err2(0.0) {
    if (m_gains.dt <= 0.0) {
        m_gains.dt = 1.0;
    }
    if (m_bounds.low > m_bounds.high) {
        double tmp = m_bounds.low;
        m_bounds.low = m_bounds.high;
        m_bounds.high = tmp;
    }
}

double DiscretePID::update(double target, double actual) {
    double err = target - actual;

    // incremental velocity form of discrete pid
    double delta_p = m_gains.kp * (err - m_err1);
    double delta_i = m_gains.ki * err * m_gains.dt;
    double delta_d = (m_gains.kd / m_gains.dt) * (err - 2.0 * m_err1 + m_err2);

    double raw_u = m_prevU + delta_p + delta_i + delta_d;
    double clamped_u = raw_u;

    if (clamped_u > m_bounds.high) {
        clamped_u = m_bounds.high;
    } else if (clamped_u < m_bounds.low) {
        clamped_u = m_bounds.low;
    }

    m_err2 = m_err1;
    m_err1 = err;
    m_prevU = m_bounds.anti_windup ? clamped_u : raw_u;

    return clamped_u;
}

void DiscretePID::clearState(double initial_u) {
    m_prevU = initial_u;
    if (m_bounds.anti_windup) {
        if (m_prevU > m_bounds.high) {
            m_prevU = m_bounds.high;
        } else if (m_prevU < m_bounds.low) {
            m_prevU = m_bounds.low;
        }
    }
    m_err1 = 0.0;
    m_err2 = 0.0;
}

void DiscretePID::applyGains(const PIDGains& gains) {
    m_gains = gains;
    if (m_gains.dt <= 0.0) {
        m_gains.dt = 1.0;
    }
}

void DiscretePID::applyBounds(const ActuatorBounds& bounds) {
    m_bounds = bounds;
    if (m_bounds.low > m_bounds.high) {
        double tmp = m_bounds.low;
        m_bounds.low = m_bounds.high;
        m_bounds.high = tmp;
    }
}

PIDGains DiscretePID::gains() const {
    return m_gains;
}

ActuatorBounds DiscretePID::bounds() const {
    return m_bounds;
}

double DiscretePID::lastOutput() const {
    return m_prevU;
}
