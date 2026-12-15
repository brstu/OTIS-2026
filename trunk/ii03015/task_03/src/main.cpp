#include <cmath>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <locale>
#include <memory>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

#include "Model.h"
#include "Model1_6.h"
#include "Model2_8.h"
#include "Model3_10.h"
#include "PIDController.h"
#include "StabilityAnalyzer.h"

namespace
{
struct CommaPunct : std::numpunct<char>
{
    char do_decimal_point() const override { return ','; }
};
}

struct SimulationConfig
{
    double target;
    int mode;
    int steps;
    double epsilon;
    double plantStep;
};

double checkInputDouble(const std::string& text);
int checkInputInt(const std::string& text, int minVal, int maxVal);
std::unique_ptr<PlantBase> createPlant(int userChoice, double& plantDt);
PidRegulator createPid();
void selectMode(int& mode, int& n, double& eps);
void simulate(const PlantBase& plant, PidRegulator& pid,
              const SimulationConfig& cfg, std::ofstream& file);

int main()
{
#ifdef _WIN32
    SetConsoleOutputCP(65001);
#endif

    std::remove("pid_result.csv");

    std::cout << "Choose controlled plant:" << std::endl;
    std::cout << " 1 - Model 1.6  (linear, 3rd order)" << std::endl;
    std::cout << " 2 - Model 2.8  (nonlinear logistic map)" << std::endl;
    std::cout << " 3 - Model 3.10 (differential equation, Euler)" << std::endl;
    const int userChoice = checkInputInt("Your choice: ", 1, 3);

    double plantDt = 1.0;
    std::unique_ptr<PlantBase> plant = createPlant(userChoice, plantDt);
    if (!plant)
    {
        std::cout << "Simulation cancelled." << std::endl;
        return 1;
    }

    PidRegulator pid = createPid();

    const double w = checkInputDouble("Target value w (setpoint) = ");

    int mode = 1;
    int n = 0;
    double eps = 0.0;
    selectMode(mode, n, eps);

    std::cout << std::setw(5)  << "t"
              << std::setw(12) << "w"
              << std::setw(12) << "e(t)"
              << std::setw(12) << "u(t)"
              << std::setw(12) << "y(t)" << std::endl;
    std::cout << std::string(53, '-') << std::endl;

    std::ofstream file("pid_result.csv");
    if (!file)
    {
        std::cout << "Error: cannot create pid_result.csv" << std::endl;
        return 1;
    }
    file.imbue(std::locale(file.getloc(), new CommaPunct));
    file << "sep=;" << std::endl;
    file << "t;w;e;u;y;y_open" << std::endl;
    file << std::fixed << std::setprecision(4);

    const SimulationConfig cfg{w, mode, n, eps, plantDt};
    simulate(*plant, pid, cfg, file);
    file.close();

    std::cout << std::endl << "Data saved to pid_result.csv" << std::endl;
    std::cout << "Run 'python plot.py' to draw graphs." << std::endl;

#ifdef _WIN32
    DWORD attached[8];
    if (GetConsoleProcessList(attached, 8) == 1)
    {
        std::cout << "\nНажмите Enter, чтобы закрыть окно...";
        std::cin.ignore(1000, '\n');
        std::cin.get();
    }
#endif

    return 0;
}

std::unique_ptr<PlantBase> createPlant(int userChoice, double& plantDt)
{
    switch (userChoice)
    {
    case 1:
    {
        std::cout << "Model 1.6: y(t+1) = a1*y(t) + a2*y(t-1) + a3*y(t-2) + b*u(t)" << std::endl;
        const double a1 = checkInputDouble("a1 = ");
        const double a2 = checkInputDouble("a2 = ");
        const double a3 = checkInputDouble("a3 = ");
        const double b  = checkInputDouble("b  = ");
        std::cout << std::endl;

        const StabilityReport report = StabilityAnalyzer::analyzeModel1_6(a1, a2, a3);
        std::cout << StabilityAnalyzer::describe(report) << std::endl;

        if (StabilityAnalyzer::needsWarning(report))
        {
            std::cout << StabilityAnalyzer::warningText(report) << std::endl;
            std::cout << "Simulate unstable plant? (Y/N): ";
            std::string answer;
            std::cin >> answer;
            if (!(answer == "y" || answer == "Y"))
                return nullptr;
        }
        return std::make_unique<LinearPlant16>(a1, a2, a3, b);
    }
    case 2:
    {
        std::cout << "Model 2.8: y(t+1) = a*y(t)*(1 - y(t)) + b*u(t) + c*sin(y(t-1)*u(t))" << std::endl;
        const double a = checkInputDouble("a = ");
        const double b = checkInputDouble("b = ");
        const double c = checkInputDouble("c = ");
        return std::make_unique<LogisticPlant28>(a, b, c);
    }
    case 3:
    {
        std::cout << "Model 3.10: dy/dt = -a*y + b + u" << std::endl;
        const double a = checkInputDouble("a = ");
        const double b = checkInputDouble("b = ");
        while (true)
        {
            plantDt = checkInputDouble("plant dt (Euler step) = ");
            if (plantDt > 0) break;
            std::cout << "dt must be positive!" << std::endl;
        }
        return std::make_unique<EulerPlant310>(a, b);
    }
    default:
        return nullptr;
    }
}

PidRegulator createPid()
{
    std::cout << std::endl << "PID controller settings:" << std::endl;
    const double Kp = checkInputDouble("Kp = ");
    const double Ki = checkInputDouble("Ki = ");
    const double Kd = checkInputDouble("Kd = ");
    double dt;
    while (true)
    {
        dt = checkInputDouble("dt (sampling step) = ");
        if (dt > 0) break;
        std::cout << "dt must be positive!" << std::endl;
    }
    double uMin;
    double uMax;
    while (true)
    {
        uMin = checkInputDouble("PID uMin = ");
        uMax = checkInputDouble("PID uMax = ");
        if (uMin < uMax) break;
        std::cout << "uMin must be less than uMax!" << std::endl;
    }
    return PidRegulator(Kp, Ki, Kd, dt, uMin, uMax);
}

void selectMode(int& mode, int& n, double& eps)
{
    std::cout << "Choose simulation mode:" << std::endl;
    std::cout << " 1 - fixed number of steps (n)" << std::endl;
    std::cout << " 2 - until |e| < eps (steady state)" << std::endl;
    mode = checkInputInt("Your choice: ", 1, 2);
    if (mode == 1)
    {
        n = checkInputInt("Input number of steps (n): ", 1, 100000);
    }
    else
    {
        while (true)
        {
            eps = checkInputDouble("eps (target accuracy) = ");
            if (eps > 0) break;
            std::cout << "eps must be positive!" << std::endl;
        }
        n = 100000;
    }
}

void simulate(const PlantBase& plant, PidRegulator& pid,
              const SimulationConfig& cfg, std::ofstream& file)
{
    std::vector<double> errs;
    std::vector<double> ctrls;
    std::vector<double> outs;
    std::vector<double> openOut;
    double y = 0.0;
    double yPrev = 0.0;
    double yPrev2 = 0.0;
    double yOpen = 0.0;
    double yOpenPrev = 0.0;
    double yOpenPrev2 = 0.0;
    bool reached = false;

    for (int t = 0; t < cfg.steps; ++t)
    {
        const double e = cfg.target - y;
        const double u = pid.compute(cfg.target, y);
        const double nextY = plant.advance(y, yPrev, yPrev2, u, cfg.plantStep);
        yPrev2 = yPrev;
        yPrev = y;
        y = nextY;

        const double nextOpen =
            plant.advance(yOpen, yOpenPrev, yOpenPrev2, 1.0, cfg.plantStep);
        yOpenPrev2 = yOpenPrev;
        yOpenPrev = yOpen;
        yOpen = nextOpen;
        openOut.push_back(yOpen);

        std::cout << std::setw(5)  << t
                  << std::setw(12) << std::fixed << std::setprecision(4) << cfg.target
                  << std::setw(12) << e
                  << std::setw(12) << u
                  << std::setw(12) << y << std::endl;

        errs.push_back(e);
        ctrls.push_back(u);
        outs.push_back(y);

        if (cfg.mode == 2 && std::fabs(e) < cfg.epsilon)
        {
            reached = true;
            std::cout << std::endl;
            std::cout << "Steady state reached: |e| < " << std::fixed
                      << std::setprecision(4) << cfg.epsilon << " in " << (t + 1)
                      << " steps." << std::endl;
            break;
        }
    }

    for (std::size_t t = 0; t < outs.size(); ++t)
    {
        file << t << ";" << cfg.target << ";" << errs[t] << ";" << ctrls[t]
             << ";" << outs[t] << ";" << openOut[t] << std::endl;
    }

    if (cfg.mode == 2 && !reached)
    {
        std::cout << std::endl;
        std::cout << "WARNING: |e| >= " << std::fixed << std::setprecision(4)
                  << cfg.epsilon << " within the step limit." << std::endl;
    }
}

double checkInputDouble(const std::string& text)
{
    double x;
    while (true)
    {
        std::cout << text;
        if (std::cin >> x) return x;
        std::cin.clear();
        std::cin.ignore(10000, '\n');
        std::cout << "Incorrect input! Try another number." << std::endl;
    }
}

int checkInputInt(const std::string& text, int minVal, int maxVal)
{
    int x;
    while (true)
    {
        std::cout << text;
        if ((std::cin >> x) && x >= minVal && x <= maxVal) return x;
        std::cin.clear();
        std::cin.ignore(10000, '\n');
        std::cout << "Enter integer from " << minVal << " to " << maxVal << "!" << std::endl;
    }
}
