#include <iostream>
#include <cmath>
#include <string>
#include <iomanip>
#include <fstream>
#include <memory>
#include <limits>

#include "model.h"
#include "pid_controller.h"

enum class ModelId {
    Model1_1,
    Model2_3,
    Model3_5
};

struct ModelSelection {
    std::unique_ptr<model> ptr;
    ModelId id = ModelId::Model1_1;
    double dt = 1.0;
};

struct SimulationMode {
    unsigned int mode = 1;
    unsigned int steps = 0;
    double epsilon = 0.0;
    unsigned int maxSteps = 10000;
};

struct PidSettings {
    double setpoint = 50.0;
    double Kp = 10.0;
    double Ki = 0.1;
    double Kd = 0.01;
    double u_min = 0.0;
    double u_max = 100.0;
};

const char* modelName(ModelId id) {
    switch (id) {
        case ModelId::Model1_1:
            return "Model 1.1";
        case ModelId::Model2_3:
            return "Model 2.3";
        case ModelId::Model3_5:
            return "Model 3.5";
    }

    return "Unknown";
}

const char* modeName(unsigned int mode) {
    if (mode == 1) {
        return "A (Fixed steps)";
    }

    return "B (Until epsilon)";
}

void ignoreBadInput() {
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

void writeHeader(std::ofstream& csv) {
    std::cout << std::setw(6) << "tau"
              << " | " << std::setw(12) << "w(tau)"
              << " | " << std::setw(12) << "y(tau)"
              << " | " << std::setw(12) << "u(tau)"
              << " | " << std::setw(12) << "e(tau)" << '\n';

    std::cout << std::string(60, '-') << '\n';

    csv << "tau;w(tau);y(tau);u(tau);e(tau)\n";
}

void writeRow(std::ofstream& csv, int tau, double w, double y, double u, double e) {
    std::cout << std::setw(6) << tau
              << " | " << std::setw(12) << std::fixed << std::setprecision(4) << w
              << " | " << std::setw(12) << y
              << " | " << std::setw(12) << u
              << " | " << std::setw(12) << e << '\n';

    csv << tau << ";" << w << ";" << y << ";" << u << ";" << e << "\n";
}

bool createModel1(ModelSelection& selection) {
    double a1 = 0.0;
    double b1 = 0.0;

    std::cout << "\n--- Model 1.1 (First-Order Inertial System) ---\n";
    std::cout << "Enter a1 b1: ";

    if (!(std::cin >> a1 >> b1)) {
        std::cerr << "Invalid input.\n";
        return false;
    }

    selection.ptr = std::make_unique<model1_1>(a1, b1);
    selection.id = ModelId::Model1_1;
    selection.dt = 1.0;

    return true;
}

bool createModel2(ModelSelection& selection) {
    double a2 = 0.0;
    double b2 = 0.0;
    double delta = 0.0;

    std::cout << "\n--- Model 2.3 (Dead-Zone Non-linearity) ---\n";
    std::cout << "Enter a2 b2 delta: ";

    if (!(std::cin >> a2 >> b2 >> delta)) {
        std::cerr << "Invalid input.\n";
        return false;
    }

    selection.ptr = std::make_unique<model2_3>(a2, b2, delta);
    selection.id = ModelId::Model2_3;
    selection.dt = 1.0;

    return true;
}

bool createModel3(ModelSelection& selection) {
    double b3 = 0.0;
    double dt = 1.0;

    std::cout << "\n--- Model 3.5 (Harmonic Driving Force) ---\n";
    std::cout << "Enter b3 dt: ";

    if (!(std::cin >> b3 >> dt)) {
        std::cerr << "Invalid input.\n";
        return false;
    }

    selection.ptr = std::make_unique<model3_5>(b3, dt);
    selection.id = ModelId::Model3_5;
    selection.dt = dt;

    return true;
}

bool selectModel(ModelSelection& selection) {
    unsigned int m = 0;

    std::cout << "Select Model: (1 - Model 1_1, 2 - Model 2_3, 3 - Model 3_5): ";

    if (!(std::cin >> m) || m < 1 || m > 3) {
        std::cerr << "Invalid model choice.\n";
        return false;
    }

    switch (m) {
        case 1:
            return createModel1(selection);
        case 2:
            return createModel2(selection);
        case 3:
            return createModel3(selection);
        default:
            return false;
    }
}

bool readFixedStepsMode(SimulationMode& mode) {
    unsigned int steps = 0;

    std::cout << "Enter number of simulation steps: ";

    if (!(std::cin >> steps) || steps == 0) {
        std::cerr << "Invalid number of steps.\n";
        return false;
    }

    mode.steps = steps;
    return true;
}

bool readEpsilonMode(SimulationMode& mode) {
    double epsilon = 0.0;

    std::cout << "Enter epsilon (error threshold): ";

    if (!(std::cin >> epsilon) || epsilon <= 0) {
        std::cerr << "Invalid epsilon.\n";
        return false;
    }

    mode.epsilon = epsilon;

    unsigned int maxSteps = 10000;

    std::cout << "Enter max steps (default 10000): ";

    if (!(std::cin >> maxSteps)) {
        ignoreBadInput();
        maxSteps = 10000;
    }

    if (maxSteps == 0) {
        maxSteps = 10000;
    }

    mode.maxSteps = maxSteps;
    mode.steps = maxSteps;

    return true;
}

bool selectSimulationMode(SimulationMode& mode) {
    unsigned int choice = 0;

    std::cout << "\nSelect Simulation Mode:\n";
    std::cout << "  1 - Mode A: Fixed number of steps\n";
    std::cout << "  2 - Mode B: Until error reaches epsilon\n";
    std::cout << "Choice: ";

    if (!(std::cin >> choice) || choice < 1 || choice > 2) {
        std::cerr << "Invalid mode choice.\n";
        return false;
    }

    mode.mode = choice;

    if (choice == 1) {
        return readFixedStepsMode(mode);
    }

    return readEpsilonMode(mode);
}

void readSetpoint(double& setpoint) {
    std::cout << "\nEnter target temperature w (default 50.0): ";

    double value = setpoint;
    std::cin >> value;

    if (std::cin.fail()) {
        value = 50.0;
        ignoreBadInput();
    }

    setpoint = value;
}

void readPidCoefficients(double& Kp, double& Ki, double& Kd) {
    std::cout << "\nEnter PID coefficients (Kp Ki Kd) [default: 10.0 0.1 0.01]: ";

    double localKp = Kp;
    double localKi = Ki;
    double localKd = Kd;

    std::cin >> localKp >> localKi >> localKd;

    if (std::cin.fail()) {
        localKp = 10.0;
        localKi = 0.1;
        localKd = 0.01;
        ignoreBadInput();
    }

    Kp = localKp;
    Ki = localKi;
    Kd = localKd;
}

void readActuatorLimits(double& u_min, double& u_max) {
    std::cout << "Enter actuator limits (u_min u_max) [default: 0 100]: ";

    double localMin = u_min;
    double localMax = u_max;

    std::cin >> localMin >> localMax;

    if (std::cin.fail()) {
        localMin = 0.0;
        localMax = 100.0;
        ignoreBadInput();
    }

    u_min = localMin;
    u_max = localMax;
}

void printParameters(
    ModelId modelId,
    const SimulationMode& mode,
    const PidSettings& settings,
    double dt
) {
    std::cout << "\n=== Simulation Parameters ===\n";
    std::cout << "Model: " << modelName(modelId) << "\n";
    std::cout << "Mode: " << modeName(mode.mode) << "\n";
    std::cout << "Setpoint: " << settings.setpoint << "\n";
    std::cout << "PID: Kp=" << settings.Kp
              << ", Ki=" << settings.Ki
              << ", Kd=" << settings.Kd << "\n";
    std::cout << "Actuator limits: [" << settings.u_min
              << ", " << settings.u_max << "]\n";
    std::cout << "dt: " << dt << "\n";
}

bool runSimulation(
    const model& plant,
    PIDController& pid,
    const SimulationMode& mode,
    double setpoint
) {
    std::ofstream csv_file("results.csv");

    if (!csv_file.is_open()) {
        std::cerr << "Failed to open results.csv for writing.\n";
        return false;
    }

    writeHeader(csv_file);

    double y = 0.0;
    bool reached = false;

    for (unsigned int tau = 0; tau < mode.steps; ++tau) {
        double u = pid.step(setpoint, y);
        y = plant.step(y, u);

        double e = setpoint - y;

        writeRow(csv_file, static_cast<int>(tau), setpoint, y, u, e);

        if (mode.mode == 2 && std::abs(e) < mode.epsilon) {
            reached = true;
            std::cout << "\n[Mode B] Error threshold reached at tau=" << tau << "\n";
            break;
        }
    }

    if (mode.mode == 2 && !reached) {
        std::cout << "\n[Mode B] Max steps reached, error threshold not met.\n";
    }

    csv_file.close();

    std::cout << "\nResults saved to results.csv\n";
    std::cout << "Run plot.py to visualize.\n";

    return true;
}

int main() {
    std::cout << "=== Task 3: PID Controllers & Automated Documentation ===\n";

    ModelSelection selection;

    if (!selectModel(selection)) {
        return 1;
    }

    SimulationMode mode;

    if (!selectSimulationMode(mode)) {
        return 1;
    }

    PidSettings settings;

    readSetpoint(settings.setpoint);
    readPidCoefficients(settings.Kp, settings.Ki, settings.Kd);
    readActuatorLimits(settings.u_min, settings.u_max);

    printParameters(selection.id, mode, settings, selection.dt);

    PIDController pid(
        settings.Kp,
        settings.Ki,
        settings.Kd,
        selection.dt,
        settings.u_min,
        settings.u_max
    );

    if (!runSimulation(*selection.ptr, pid, mode, settings.setpoint)) {
        return 1;
    }

    return 0;
}