#pragma once

/**
 * @brief Класс дискретного ПИД-регулятора с защитой от интегрального насыщения (Anti-windup).
 */
class PID {
private:
    double Kp;
    double Ki;
    double Kd;
    double T0; 
    double u_min; 
    double u_max; 
    
    double e_prev1 = 0.0;
    double e_prev2 = 0.0;
    double u_prev = 0.0;
    
    double integral = 0.0; 

public:
    PID(double kp, double ki, double kd, double t0, double min_u, double max_u);
    
    /**
     * @brief Вычисление нового управляющего воздействия.
     * @param setpoint Желаемое значение (w(t)).
     * @param current_value Текущее значение (y(t)).
     * @return Управляющее воздействие u(t).
     */
    double compute(double setpoint, double current_value);
    
    void reset();
};