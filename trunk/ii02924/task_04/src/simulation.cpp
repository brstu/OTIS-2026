#include "simulation.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>

double LinearPlant::output() const {
    return current_;
}

double LinearPlant::update(double input) {
    const double next = 0.5 * current_ + 0.2 * previous_ + 0.1 * older_ + 0.4 * input;
    older_ = previous_;
    previous_ = current_;
    current_ = next;
    return current_;
}

PIDController::PIDController(Gains gains) : gains_(gains) {}

double PIDController::update(double error) {
    constexpr double dt = 0.1;
    constexpr double minimum = -5.0;
    constexpr double maximum = 5.0;

    const double derivative = firstStep_ ? 0.0 : (error - previousError_) / dt;
    const double candidateIntegral = integral_ + error * dt;
    const double raw = gains_.kp * error + gains_.ki * candidateIntegral + gains_.kd * derivative;
    const bool pushesHigh = raw > maximum && error > 0.0;
    const bool pushesLow = raw < minimum && error < 0.0;
    if (!pushesHigh && !pushesLow) {
        integral_ = candidateIntegral;
    }
    previousError_ = error;
    firstStep_ = false;
    return std::clamp(raw, minimum, maximum);
}

int Experiment::coolingEnd() const {
    return cooling == Cooling::temporary ? start + duration : steps;
}

double Experiment::disturbanceAt(int step) const {
    return step >= start && step < coolingEnd() ? strength : 0.0;
}

void Experiment::validate() const {
    if (!std::isfinite(setpoint) || setpoint < 0.1 || setpoint > 5.0 ||
        !std::isfinite(strength) || strength < 0.0 || strength > 3.0 ||
        steps < 20 || steps > 1000 || start < 1 || start >= steps) {
        throw std::invalid_argument("Invalid experiment settings");
    }
    if (cooling == Cooling::temporary && (duration < 1 || duration >= steps - start)) {
        throw std::invalid_argument("Temporary cooling must end before the last simulated step");
    }
}

Metrics measure(const Experiment& experiment, const std::vector<Sample>& samples) {
    constexpr double tolerance = 0.01;
    constexpr int consecutiveSteps = 5;
    constexpr int tailSize = 20;
    const int end = experiment.coolingEnd();
    const double baseline = samples[experiment.start - 1].temperature;

    double lowest = baseline;
    for (int step = experiment.start; step < end; ++step) {
        lowest = std::min(lowest, samples[step].temperature);
    }

    std::optional<int> recovery;
    if (experiment.cooling == Cooling::temporary) {
        int inside = 0;
        for (int step = end; step < experiment.steps; ++step) {
            const double deviation = std::abs(samples[step].temperature - baseline);
            inside = deviation <= tolerance ? inside + 1 : 0;
            if (inside == consecutiveSteps) {
                recovery = step - end + 1;
                break;
            }
        }
    }

    const int firstTailStep = std::max(experiment.steps - tailSize,
                                      experiment.cooling == Cooling::temporary ? end : experiment.start);
    double errorSum = 0.0;
    for (int step = firstTailStep; step < experiment.steps; ++step) {
        errorSum += std::abs(experiment.setpoint - samples[step].temperature);
    }
    return {baseline, baseline - lowest, recovery, errorSum / (experiment.steps - firstTailStep)};
}

std::vector<Result> compareControllers(const Experiment& experiment) {
    experiment.validate();
    const Gains configurations[] = {
        {"P", 0.8, 0.0, 0.0},
        {"PI", 0.8, 0.4, 0.0},
        {"PID", 0.8, 0.4, 0.03},
    };

    std::vector<Result> results;
    for (const Gains gains : configurations) {
        LinearPlant plant;
        PIDController controller(gains);
        std::vector<Sample> samples;
        samples.reserve(experiment.steps);
        for (int step = 0; step < experiment.steps; ++step) {
            const double control = controller.update(experiment.setpoint - plant.output());
            const double temperature = plant.update(control - experiment.disturbanceAt(step));
            samples.push_back({temperature, control});
        }
        const Metrics metrics = measure(experiment, samples);
        results.push_back({gains, std::move(samples), metrics});
    }
    return results;
}
