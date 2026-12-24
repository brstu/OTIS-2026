#pragma once

#include <optional>
#include <vector>

struct Gains {
    const char* name;
    double kp;
    double ki;
    double kd;
};

class LinearPlant {
public:
    double output() const;
    double update(double input);

private:
    double current_ = 0.0;
    double previous_ = 0.0;
    double older_ = 0.0;
};

class PIDController {
public:
    explicit PIDController(Gains gains);
    double update(double error);

private:
    Gains gains_;
    double integral_ = 0.0;
    double previousError_ = 0.0;
    bool firstStep_ = true;
};

enum class Cooling { temporary, permanent };

struct Experiment {
    Cooling cooling;
    double setpoint;
    double strength;
    int start;
    int duration;
    int steps;

    int coolingEnd() const;
    double disturbanceAt(int step) const;
    void validate() const;
};

struct Sample {
    double temperature;
    double control;
};

struct Metrics {
    double baseline;
    double maximumDrop;
    std::optional<int> recoverySteps;
    double finalError;
};

struct Result {
    Gains gains;
    std::vector<Sample> samples;
    Metrics metrics;
};

Metrics measure(const Experiment& experiment, const std::vector<Sample>& samples);
std::vector<Result> compareControllers(const Experiment& experiment);
