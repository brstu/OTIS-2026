#pragma once

class PIDController {
private:
    double Kp;
    double Ki;
    double Kd;
    double dt;
    double prev_error = 0; 
    double integral = 0;
    double max_output;
    double min_output;

public:
    PIDController(double kp, double ki, double kd, double dt, double min_out, double max_out);
    double calculate(double setpoint, double current_value);
    void reset();
};