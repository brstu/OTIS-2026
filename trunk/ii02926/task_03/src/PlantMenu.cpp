/**
 * @file PlantMenu.cpp
 * @brief Реализация консольных диалогов для ЛР №3.
 */
#include "PlantMenu.h"

#include <istream>
#include <ostream>
#include <string>

#include "ConsoleInput.h"
#include "Model1_7.h"
#include "Model2_9.h"
#include "Model3_1.h"

namespace {

constexpr int kMaxSteps = 100000;            ///< Верхний предел числа тактов в режиме А и Б.
constexpr double kModel31InitialY = 1.0;     ///< Начальное состояние Model3_1 (INITIAL_Y из ЛР №2).
constexpr double kModel31DefaultDt = 0.01;   ///< Шаг Эйлера по умолчанию для Model3_1.

/** @brief Запрашивает число, пока оно не станет строго положительным. */
double readPositive(std::istream& in, std::ostream& out, const std::string& prompt, double def) {
    while (true) {
        const double v = readDouble(in, out, prompt, def);
        if (v > 0.0) {
            return v;
        }
        out << "  Value must be positive!\n";
    }
}

/**
 * @brief Печатает отчёт об устойчивости и при необходимости спрашивает подтверждение.
 * @return true, если объект устойчив или пользователь согласился его использовать.
 */
bool confirmStability(std::istream& in, std::ostream& out, const Model& plant) {
    if (plant.isStable()) {
        return true;
    }
    const std::string warning = plant.stabilityWarning();
    out << '\n' << (warning.empty() ? "WARNING: plant is not asymptotically stable." : warning)
        << '\n';
    out << "Simulate unstable plant? (Y/N) [N]: ";
    std::string answer;
    if (!std::getline(in, answer)) {
        throw InputClosed();
    }
    return !answer.empty() && (answer[0] == 'y' || answer[0] == 'Y');
}

}  // namespace

PlantSetup selectPlant(std::istream& in, std::ostream& out) {
    out << "Choose controlled plant:\n"
        << " 1 - Model 1.7: y(t+1) = a*y(t) + b1*u(t) + b2*u(t-1) + b3*u(t-2)\n"
        << " 2 - Model 2.9: y(t+1) = a*y(t) + b*sqrt(|u(t)|)*sign(u(t))\n"
        << " 3 - Model 3.1: dy/dt = -a*y (Euler), output does not depend on u\n";
    const int choice = readChoice(in, out, "Your choice: ", 1, 3);

    PlantSetup setup;
    switch (choice) {
        case 1: {
            const double a = readDouble(in, out, "a", 0.5);
            const double b1 = readDouble(in, out, "b1", 0.4);
            const double b2 = readDouble(in, out, "b2", 0.2);
            const double b3 = readDouble(in, out, "b3", 0.1);
            setup.model = std::make_unique<Model1_7>(a, b1, b2, b3);
            break;
        }
        case 2: {
            const double a = readDouble(in, out, "a", 0.5);
            const double b = readDouble(in, out, "b", 1.0);
            setup.model = std::make_unique<Model2_9>(a, b);
            break;
        }
        default: {
            const double a = readDouble(in, out, "a", 0.5);
            const double dt = readPositive(in, out, "h (Euler step)", kModel31DefaultDt);
            setup.model = std::make_unique<Model3_1>(a, dt);
            setup.initialOutput = kModel31InitialY;
            setup.controllable = false;
            out << "\nNOTE: Model 3.1 ignores the control input u, so the PID cannot "
                   "influence y; u will only saturate.\n";
            break;
        }
    }

    out << "\nPlant: " << setup.model->name() << '\n';
    if (!confirmStability(in, out, *setup.model)) {
        out << "Simulation cancelled.\n";
        setup.model.reset();
    }
    return setup;
}

PidController::Config readPidConfig(std::istream& in, std::ostream& out) {
    out << "\nPID controller settings:\n";
    PidController::Config cfg;
    cfg.kp = readDouble(in, out, "Kp", 0.5);
    cfg.ki = readDouble(in, out, "Ki", 0.5);
    cfg.kd = readDouble(in, out, "Kd", 0.2);
    cfg.dt = readPositive(in, out, "dt (sampling step)", 1.0);
    while (true) {
        cfg.uMin = readDouble(in, out, "PID uMin", -20.0);
        cfg.uMax = readDouble(in, out, "PID uMax", 20.0);
        if (PidController::isValid(cfg)) {
            return cfg;
        }
        out << "  uMin must be less than uMax! Enter other numbers.\n";
    }
}

SimParams readSimParams(std::istream& in, std::ostream& out, double initialOutput) {
    SimParams params;
    params.initialOutput = initialOutput;
    params.setpoint = readDouble(in, out, "\nSetpoint w", 10.0);

    out << "Choose simulation mode:\n"
        << " 1 - Mode A: fixed number of steps n\n"
        << " 2 - Mode B: until |e| < eps (steady state)\n";
    const int mode = readChoice(in, out, "Your choice: ", 1, 2);

    if (mode == 1) {
        params.mode = SimMode::FixedSteps;
        while (true) {
            params.steps = readInt(in, out, "Number of steps n", 20);
            if (params.steps >= 1 && params.steps <= kMaxSteps) {
                break;
            }
            out << "  Enter integer from 1 to " << kMaxSteps << "!\n";
        }
    } else {
        params.mode = SimMode::UntilSettled;
        params.eps = readPositive(in, out, "eps (target accuracy)", 0.05);
        params.maxSteps = kMaxSteps;
    }
    return params;
}
