#pragma once

struct PidConfig {
    double kp{1.0};
    double ki{0.1};
    double kd{0.0};
    double dt{0.1};
    double uMin{-50.0};
    double uMax{50.0};
};

class DiscretePidController {
public:
    explicit DiscretePidController(const PidConfig& cfg);

    double update(double setpoint, double measurement);
    void reset() noexcept;

private:
    PidConfig cfg_;
    double prevOutput_{0.0};
    double e0_{0.0};
    double e1_{0.0};
    double e2_{0.0};
};
