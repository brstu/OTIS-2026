#pragma once

class PidController {
public:
    PidController(double kp, double ki, double kd, double dt,
                  double minimumOutput, double maximumOutput);

    double compute(double setpoint, double currentOutput);
    void reset();

private:
    double kp_;
    double ki_;
    double kd_;
    double dt_;
    double minimumOutput_;
    double maximumOutput_;
    double integral_{0.0};
    double previousError_{0.0};
    bool hasPreviousError_{false};
};
