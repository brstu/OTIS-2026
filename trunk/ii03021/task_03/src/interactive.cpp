#include "interactive.hpp"

#include <cctype>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string_view>

namespace pidlab {

namespace {

std::string trim(std::string_view s) {
    const auto b = s.find_first_not_of(" \t\r\n");
    if (b == std::string_view::npos) return "";
    return std::string(s.substr(b, s.find_last_not_of(" \t\r\n") - b + 1));
}

std::string num(double v) {
    std::ostringstream s;
    s << v;
    return s.str();
}

bool readLine(std::istream& in, std::string& line) {
    if (!std::getline(in, line)) return false;
    line = trim(line);
    return true;
}

/// Запросить число в диапазоне [lo, hi]. Пустой ввод — значение по умолчанию.
bool askDouble(std::istream& in, std::ostream& out, const std::string& prompt, double& value, double lo,
               double hi) {
    for (;;) {
        out << prompt << " [" << num(value) << "]: " << std::flush;
        std::string line;
        if (!readLine(in, line)) return false;
        if (line.empty()) return true;
        char* end = nullptr;
        const double v = std::strtod(line.c_str(), &end);
        if (end == line.c_str() || *end != '\0' || v < lo || v > hi) {
            out << "  Invalid value. Allowed range: " << num(lo) << " .. " << num(hi) << ".\n";
            continue;
        }
        value = v;
        return true;
    }
}

bool askInt(std::istream& in, std::ostream& out, const std::string& prompt, long& value, long lo, long hi) {
    for (;;) {
        out << prompt << " [" << value << "]: " << std::flush;
        std::string line;
        if (!readLine(in, line)) return false;
        if (line.empty()) return true;
        char* end = nullptr;
        const double v = std::strtod(line.c_str(), &end);
        if (end == line.c_str() || *end != '\0' || v != static_cast<double>(static_cast<long>(v)) ||
            v < static_cast<double>(lo) || v > static_cast<double>(hi)) {
            out << "  Invalid value. Enter an integer " << lo << " .. " << hi << ".\n";
            continue;
        }
        value = static_cast<long>(v);
        return true;
    }
}

PlantType modelToPlantType(long model) {
    if (model == 2) return PlantType::Nonlinear;
    if (model == 3) return PlantType::Ode;
    return PlantType::Linear;
}

bool askPlantAndCoefficients(std::istream& in, std::ostream& out, CliOptions& o) {
    out << "Plant model:\n"
           "  1. Linear 1.2     y[t+1] = a*y[t] + b*u[t-k]        (control delay)\n"
           "  2. Nonlinear 2.4  y[t+1] = a*y[t]*cos(y[t]) + b*ln(1+|u[t]|)\n"
           "  3. Differential 3.6  dy/dt = a*y^3 + b*u            (Euler method)\n";
    long model = 1;
    if (!askInt(in, out, "Model", model, 1, 3)) return false;
    o.plant = modelToPlantType(model);

    const PlantCoefficients dc = defaultCoefficients(o.plant);
    double a = dc.a;
    double b = dc.b;
    out << "\nPlant coefficients:\n";
    if (!askDouble(in, out, "  a", a, -1e6, 1e6)) return false;
    if (!askDouble(in, out, "  b", b, -1e6, 1e6)) return false;
    o.plantOv = {};
    o.plantOv.a = a;
    o.plantOv.b = b;

    if (o.plant == PlantType::Linear) {
        long k = dc.delay;
        if (!askInt(in, out, "  delay k (>= 1)", k, 1, 100000)) return false;
        o.plantOv.delay = static_cast<int>(k);
    }
    return true;
}

bool askModeChoice(std::istream& in, std::ostream& out, SimMode& mode) {
    out << "\nSimulation mode:\n  A. fixed number of steps n\n  B. run until |e| <= epsilon\n";
    for (;;) {
        out << "Mode [A]: " << std::flush;
        std::string line;
        if (!readLine(in, line)) return false;
        if (line.empty() || line == "A" || line == "a") {
            mode = SimMode::FixedSteps;
            return true;
        }
        if (line == "B" || line == "b") {
            mode = SimMode::UntilSettled;
            return true;
        }
        out << "  Enter A or B.\n";
    }
}

bool askSimulationMode(std::istream& in, std::ostream& out, SimConfig& sim) {
    if (!askModeChoice(in, out, sim.mode)) return false;
    if (sim.mode == SimMode::FixedSteps) {
        long n = 100;
        if (!askInt(in, out, "Number of steps n", n, 1, 1000000)) return false;
        sim.steps = static_cast<std::size_t>(n);
        return true;
    }
    sim.epsilon = 0.01;
    return askDouble(in, out, "Tolerance epsilon", sim.epsilon, 1e-12, 1e9);
}

bool askActuatorLimits(std::istream& in, std::ostream& out, PidParams& pid, const PidParams& defaults) {
    out << "\nActuator limits (control signal u):\n";
    for (;;) {
        if (!askDouble(in, out, "  u min", pid.uMin, -1e9, 1e9)) return false;
        if (!askDouble(in, out, "  u max", pid.uMax, -1e9, 1e9)) return false;
        if (pid.uMin < pid.uMax) return true;
        out << "  u min must be less than u max.\n";
        pid.uMin = defaults.uMin;
        pid.uMax = defaults.uMax;
    }
}

}  // namespace

bool askYesNo(std::istream& in, std::ostream& out, const std::string& question, bool defaultYes) {
    for (;;) {
        out << question << (defaultYes ? " [Y/n]: " : " [y/N]: ") << std::flush;
        std::string line;
        if (!readLine(in, line)) return false;
        if (line.empty()) return defaultYes;
        const auto c = static_cast<char>(std::tolower(static_cast<unsigned char>(line[0])));
        if (c == 'y' || c == 'd') return true;
        if (c == 'n') return false;
        out << "  Please answer y or n.\n";
    }
}

bool runInteractiveSetup(std::istream& in, std::ostream& out, CliOptions& o) {
    out << "\n==================================================\n"
        << " PID temperature controller - Lab 3, variant 2\n"
        << " Press Enter to accept the value in [brackets].\n"
        << "==================================================\n\n";

    if (!askPlantAndCoefficients(in, out, o)) return false;
    if (!askSimulationMode(in, out, o.sim)) return false;

    out << "\nTemperatures:\n";
    o.sim.setpoint = 20.0;
    o.sim.y0 = 0.0;
    if (!askDouble(in, out, "  Setpoint w (target temperature)", o.sim.setpoint, -1e6, 1e6)) return false;
    if (!askDouble(in, out, "  Initial temperature y0", o.sim.y0, -1e6, 1e6)) return false;

    const PidParams g = defaultGains(o.plant);
    o.pid = g;
    out << "\nPID gains (defaults are tuned for this model):\n";
    if (!askDouble(in, out, "  Kp", o.pid.kp, 0, 1e6)) return false;
    if (!askDouble(in, out, "  Ki", o.pid.ki, 0, 1e6)) return false;
    if (!askDouble(in, out, "  Kd", o.pid.kd, 0, 1e6)) return false;
    if (!askDouble(in, out, "  Time step dt, s", o.pid.dt, 1e-6, 1e6)) return false;
    o.sim.dt = o.pid.dt;

    if (!askActuatorLimits(in, out, o.pid, g)) return false;

    out << "\nOutput:\n";
    long step = 1;
    if (!askInt(in, out, "  Print every N-th row of the table", step, 1, 1000000)) return false;
    o.tableStep = static_cast<std::size_t>(step);
    o.noPlot = !askYesNo(in, out, "  Build chart and open it in the browser?", true);
    o.noOpen = false;
    out << "\n";
    return true;
}

}  // namespace pidlab
