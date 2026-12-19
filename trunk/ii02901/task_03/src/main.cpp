#include <iostream>
#include <cmath>
#include <string>
#include <iomanip>
#include <fstream>
#include <memory>
#include <limits>
#include "model.h"
#include "pid_controller.h"


void writeHeader(std::ofstream& csv) {
    std::cout << std::setw(6) << "tau"
        << " | " << std::setw(12) << "w(tau)"
        << " | " << std::setw(12) << "y(tau)"
        << " | " << std::setw(12) << "u(tau)"
        << " | " << std::setw(12) << "e(tau)" << "\n";
    std::cout << std::string(60, '-') << "\n";

    csv << "tau;w(tau);y(tau);u(tau);e(tau)\n";
}

void writeRow(std::ofstream& csv, int tau, double w, double y, double u, double e) {
    std::cout << std::setw(6) << tau
        << " | " << std::setw(12) << std::fixed << std::setprecision(4) << w
        << " | " << std::setw(12) << y
        << " | " << std::setw(12) << u
        << " | " << std::setw(12) << e << "\n";

    csv << tau << ";" << w << ";" << y << ";" << u << ";" << e << "\n";
}

int main() {
    std::cout << "=== Task 3: PID Controllers & Automated Documentation ===\n\n";

    unsigned int m;
    std::cout << "Select Model: (1 - Model 1_1, 2 - Model 2_3, 3 - Model 3_5): ";
    if (!(std::cin >> m) || m < 1 || m > 3) {
        std::cerr << "Invalid model choice.\n";
        return 1;
    }

    std::unique_ptr<model> selectedModel;
    std::string modelName;
    double dt = 1.0;

    switch (m) {
    case 1: {
        double a1, b1;
        std::cout << "\n--- Model 1.1 (First-Order Inertial System) ---\n";
        std::cout << "Enter a1 b1: ";
        if (!(std::cin >> a1 >> b1)) {
            std::cerr << "Invalid input.\n";
            return 1;
        }
        selectedModel = std::make_unique<model1_1>(a1, b1);
        modelName = "Model 1.1";
        dt = 1.0;
        break;
    }
    case 2: {
        double a2, b2, delta;
        std::cout << "\n--- Model 2.3 (Dead-Zone Non-linearity) ---\n";
        std::cout << "Enter a2 b2 delta: ";
        if (!(std::cin >> a2 >> b2 >> delta)) {
            std::cerr << "Invalid input.\n";
            return 1;
        }
        selectedModel = std::make_unique<model2_3>(a2, b2, delta);
        modelName = "Model 2.3";
        dt = 1.0;
        break;
    }
    case 3: {
        double b3;
        std::cout << "\n--- Model 3.5 (Harmonic Driving Force) ---\n";
        std::cout << "Enter b3 dt: ";
        if (!(std::cin >> b3 >> dt)) {
            std::cerr << "Invalid input.\n";
            return 1;
        }
        selectedModel = std::make_unique<model3_5>(b3, dt);
        modelName = "Model 3.5";
        break;
    }
    default:
        return 1;
    }

    unsigned int mode;
    std::cout << "\nSelect Simulation Mode:\n";
    std::cout << "  1 - Mode A: Fixed number of steps\n";
    std::cout << "  2 - Mode B: Until error reaches epsilon\n";
    std::cout << "Choice: ";
    if (!(std::cin >> mode) || mode < 1 || mode > 2) {
        std::cerr << "Invalid mode choice.\n";
        return 1;
    }

    unsigned int n = 0;
    double epsilon = 0.0;
    unsigned int max_steps = 10000;

    if (mode == 1) {
        std::cout << "Enter number of simulation steps: ";
        if (!(std::cin >> n) || n == 0) {
            std::cerr << "Invalid number of steps.\n";
            return 1;
        }
    }
    else {
        std::cout << "Enter epsilon (error threshold): ";
        if (!(std::cin >> epsilon) || epsilon <= 0) {
            std::cerr << "Invalid epsilon.\n";
            return 1;
        }
        std::cout << "Enter max steps (default 10000): ";
        std::cin >> max_steps;
        if (max_steps == 0) max_steps = 10000;
        n = max_steps;
    }

    double setpoint;
    std::cout << "\nEnter target temperature w (default 50.0): ";
    std::cin >> setpoint;
    if (std::cin.fail()) {
        setpoint = 50.0;
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }

    double Kp, Ki, Kd;
    std::cout << "\nEnter PID coefficients (Kp Ki Kd) [default: 10.0 0.1 0.01]: ";
    std::cin >> Kp >> Ki >> Kd;
    if (std::cin.fail()) {
        Kp = 10.0;
        Ki = 0.1;
        Kd = 0.01;
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }

    double u_min, u_max;
    std::cout << "Enter actuator limits (u_min u_max) [default: 0 100]: ";
    std::cin >> u_min >> u_max;
    if (std::cin.fail()) {
        u_min = 0.0;
        u_max = 100.0;
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }

    std::cout << "\n=== Simulation Parameters ===\n";
    std::cout << "Model: " << modelName << "\n";
    std::cout << "Mode: " << (mode == 1 ? "A (Fixed steps)" : "B (Until epsilon)") << "\n";
    std::cout << "Setpoint: " << setpoint << "\n";
    std::cout << "PID: Kp=" << Kp << ", Ki=" << Ki << ", Kd=" << Kd << "\n";
    std::cout << "Actuator limits: [" << u_min << ", " << u_max << "]\n";
    std::cout << "dt: " << dt << "\n\n";

    PIDController pid(Kp, Ki, Kd, dt, u_min, u_max);

    std::ofstream csv_file("results.csv");
    if (!csv_file.is_open()) {
        std::cerr << "Failed to open results.csv for writing.\n";
        return 1;
    }

    writeHeader(csv_file);

    double y = 0.0;
    bool reached = false;

    for (unsigned int tau = 0; tau < n; ++tau) {
        double u = pid.step(setpoint, y);
        y = selectedModel->step(y, u);

        double e = setpoint - y;
        writeRow(csv_file, static_cast<int>(tau), setpoint, y, u, e);

        if (mode == 2 && std::abs(e) < epsilon) {
            reached = true;
            std::cout << "\n[Mode B] Error threshold reached at tau=" << tau << "\n";
            break;
        }
    }

    if (mode == 2 && !reached) {
        std::cout << "\n[Mode B] Max steps reached, error threshold not met.\n";
    }

    csv_file.close();

    std::cout << "\nResults saved to results.csv\n";
    std::cout << "Run plot.py to visualize.\n";

    return 0;
}