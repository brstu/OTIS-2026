#pragma once

class PIDController {
private:
    double Kp;
    double Ki; 
    double Kd;  
    double dt; 
    double u_min;
    double u_max;

    double e_prev1;
    double e_prev2; 
    double u_prev;

public:

    PIDController(double Kp, double Ki, double Kd, double dt,
        double u_min, double u_max);

    void reset();

    double step(double setpoint, double output);
};
