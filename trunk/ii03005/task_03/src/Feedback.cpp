/** @file Feedback.cpp
 *  @brief Обратная связь, насыщение нагревателя и условия завершения.
 */
#include "Feedback.h"
#include "Model1_8.h"
#include "Model2_3.h"
#include "Model3_3.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace thermal {

IncrementalPid::IncrementalPid(Gains gains, double dt) {
    if (!std::isfinite(dt) || dt <= 0.0) {
        throw std::invalid_argument("Неверный период дискретизации");
    }
    const double slope = gains.kd / dt;
    q0_ = gains.kp + gains.ki * dt + slope;
    q1_ = -gains.kp - 2.0 * slope;
    q2_ = slope;
    if (!std::isfinite(q0_) || !std::isfinite(q1_) || !std::isfinite(q2_)) {
        throw std::invalid_argument("Неверные коэффициенты ПИД");
    }
}

double IncrementalPid::command(double error) {
    const double delta = q0_ * error + q1_ * previous_ + q2_ * older_;
    if (!std::isfinite(delta)) {
        throw std::overflow_error("Недопустимое приращение мощности");
    }
    // Сохраняется фактически приложенная мощность, без избытка за пределом.
    power_ = std::clamp(power_ + delta, 0.0, 100.0);
    older_ = previous_;
    previous_ = error;
    return power_;
}

Plant makePlant(DynamicModelKind kind, double initial) {
    switch (kind) {
    case DynamicModelKind::Linear18: {
        constexpr double a1 = 0.5;
        constexpr double a2 = 0.2;
        return {"1.8", 1.0, {1.0, 0.45, 0.10}, StabilityAnalyzer::analyzeModel18(a1, a2),
                std::make_unique<Model1_8>(a1, a2, 0.4, 0.1, initial)};
    }
    case DynamicModelKind::DeadZone23: {
        constexpr double a = 0.6;
        return {"2.3", 1.0, {0.75, 0.60, 0.04}, StabilityAnalyzer::analyzeModel23(a),
                std::make_unique<Model2_3>(a, 0.5, 0.2, initial)};
    }
    case DynamicModelKind::Euler33: {
        constexpr double a = 0.5;
        constexpr double dt = 0.1;
        return {"3.3", dt, {1.2, 0.75, 0.01}, StabilityAnalyzer::analyzeModel33(a, dt),
                std::make_unique<Model3_3>(a, 0.8, dt, initial)};
    }
    }
    throw std::invalid_argument("Неизвестная модель");
}

std::vector<Reading> simulate(Plant& plant, Gains gains, const Experiment& request) {
    if (!plant.object || !std::isfinite(plant.object->currentState()) ||
        !std::isfinite(request.target) || request.steps < 1 ||
        (request.epsilon.has_value() &&
         (!std::isfinite(*request.epsilon) || *request.epsilon <= 0))) {
        throw std::invalid_argument("Неверные условия эксперимента");
    }
    IncrementalPid controller(gains, plant.dt);
    const double start = plant.object->currentState();
    std::vector<Reading> rows{{0.0, start, request.target - start}};
    for (int step = 0; step < request.steps; ++step) {
        const double error = rows.back().error;
        if (request.epsilon.has_value() && std::abs(error) <= *request.epsilon) {
            break;
        }
        const double power = controller.command(error);
        const double next = plant.object->step(power);
        rows.push_back({power, next, request.target - next});
    }
    return rows;
}

} // namespace thermal
