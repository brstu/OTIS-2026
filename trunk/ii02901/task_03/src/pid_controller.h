#pragma once

class PIDController {
private:
    double Kp;
    double Ki; 
    double Kd;  
    double dt; 
    double u_min;
    double u_max;

    double e_prev1 = 0.0;
    double e_prev2 = 0.0; 
    double u_prev = 0.0;

public:

    PIDController(double Kp, double Ki, double Kd, double dt,
        double u_min, double u_max);

    void reset();

    double step(double setpoint, double output);
};
