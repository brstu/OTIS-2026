/**
 * @file plant_models.cpp
 * @brief implementation of thermal plant models for variant 16.
 */

#include "plant_models.hpp"
#include <cmath>

using namespace std;

PlantBase::PlantBase(double y0) : m_y1(y0), m_y2(0.0), m_y3(0.0) {}

double PlantBase::currentOutput() const {
    return m_y1;
}

void PlantBase::reinitialize(double y0) {
    m_y1 = y0;
    m_y2 = 0.0;
    m_y3 = 0.0;
}

LinearPlant1_6::LinearPlant1_6(double a1, double a2, double a3, double b, double y0)
    : PlantBase(y0), m_a1(a1), m_a2(a2), m_a3(a3), m_b(b) {}

double LinearPlant1_6::advance(double u) {
    // third-order linear recurrence
    double next_val = m_a1 * m_y1 + m_a2 * m_y2 + m_a3 * m_y3 + m_b * u;
    m_y3 = m_y2;
    m_y2 = m_y1;
    m_y1 = next_val;
    return next_val;
}

string LinearPlant1_6::title() const {
    return "Model 1.6";
}

NonlinearPlant2_10::NonlinearPlant2_10(double a, double b, double y0)
    : PlantBase(y0), m_a(a), m_b(b) {}

double NonlinearPlant2_10::advance(double u) {
    // hyperbolic tangent input nonlinearity
    double next_val = m_a * m_y1 + m_b * tanh(u);
    m_y3 = 0.0;
    m_y2 = 0.0;
    m_y1 = next_val;
    return next_val;
}

string NonlinearPlant2_10::title() const {
    return "Model 2.10";
}

DecayPlant3_4::DecayPlant3_4(double a, double dt, double y0)
    : PlantBase(y0), m_a(a), m_dt(dt) {}

double DecayPlant3_4::advance(double u) {
    // quadratic self-decay with euler step
    double rate = -m_a * m_y1 * m_y1;
    double next_val = m_y1 + m_dt * rate + u;
    m_y3 = 0.0;
    m_y2 = 0.0;
    m_y1 = next_val;
    return next_val;
}

string DecayPlant3_4::title() const {
    return "Model 3.4";
}

PlantBase* buildPlant(PlantKind kind, const PlantParams& params) {
    if (kind == PlantKind::NONLINEAR_2_10) {
        return new NonlinearPlant2_10(params.a1, params.b, params.init_temp);
    }
    if (kind == PlantKind::DECAY_3_4) {
        return new DecayPlant3_4(params.a1, params.step_dt, params.init_temp);
    }
    return new LinearPlant1_6(params.a1, params.a2, params.a3, params.b, params.init_temp);
}
