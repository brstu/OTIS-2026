#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <string_view>

#include "InputSignal.h"
#include "Model.h"
#include "Model1_8.h"
#include "Model2_3.h"
#include "Model3_3.h"
#include "StabilityAnalyzer.h"

struct ExperimentConfig {
    int total_ticks{30};
    int model_id{1};
    DiscreteSignalPattern signal_type{DiscreteSignalPattern::HeavisideStep};
};

static double readField(const char* label, double fallback) {
    std::cout << label << " [" << fallback << "]: ";
    if (std::string line; std::getline(std::cin, line) && !line.empty()) {
        std::istringstream stream(line);
        double value = fallback;
        if (stream >> value) return value;
    }
    return fallback;
}

static ExperimentConfig configureExperiment(int argc, char* argv[]) {
    ExperimentConfig cfg;
    if (argc > 1) {
        std::istringstream stream(argv[1]);
        int value = 30;
        if (stream >> value) cfg.total_ticks = std::clamp(value, 1, 1000);
    } else {
        std::cout << "Enter simulation steps [30]: ";
        if (std::string line; std::getline(std::cin, line) && !line.empty()) {
            std::istringstream stream(line);
            int value = 30;
            if (stream >> value) cfg.total_ticks = std::clamp(value, 1, 1000);
        }
    }

    std::cout << "\nChoose dynamic system:\n"
              << " 1) Linear ARX (Model 1.8)\n"
              << " 2) Dead-zone non-linear (Model 2.3)\n"
              << " 3) Continuous ODE (Model 3.3, Euler discretization)\n"
              << "Selection: ";
    if (std::string line; std::getline(std::cin, line) && !line.empty()) {
        std::istringstream stream(line);
        int value = 1;
        if (stream >> value) cfg.model_id = std::clamp(value, 1, 3);
    }

    std::cout << "\nChoose excitation type:\n"
              << " 1) Heaviside Step\n"
              << " 2) Dirac Impulse\n"
              << " 3) Sinusoidal Wave\n"
              << "Selection: ";
    if (std::string line; std::getline(std::cin, line) && !line.empty()) {
        std::istringstream stream(line);
        int value = 1;
        if (stream >> value) {
            if (value == 2) cfg.signal_type = DiscreteSignalPattern::DiracImpulse;
            else if (value == 3) cfg.signal_type = DiscreteSignalPattern::SinusoidalWave;
        }
    }
    return cfg;
}

// В консоль передаются только числовые компоненты полюсов и фиксированные подписи.
static void printStability(const StabilityReport& report, int modelId) {
    std::cout << "\n=== Stability analysis ===\n";
    const auto& roots = report.characteristic_roots;
    if (roots.size() == 2) {
        std::cout << "Model 1.8: корни z1 = (" << roots[0].real() << ',' << roots[0].imag()
                  << "), z2 = (" << roots[1].real() << ',' << roots[1].imag() << "). ";
    } else if (roots.size() == 1) {
        const double pole = roots.front().real();
        std::cout << (modelId == 2 ? "Model 2.3: " : "Model 3.3: ")
                  << "полюс z = " << pole << ", |z| = " << std::abs(pole) << ". ";
    } else {
        std::cerr << "Не удалось вычислить полюса. Проверьте коэффициенты.\n";
        return;
    }
    if (report.asymptotically_stable) {
        std::cout << "Система асимптотически устойчива.\n";
    } else {
        std::cout << "Система не является асимптотически устойчивой.\n"
                     "WARNING: selected parameters may produce a non-decaying or "
                     "divergent response. Simulation will continue by user request/default.\n";
    }
}

int main(int argc, char* argv[]) {
    const ExperimentConfig cfg = configureExperiment(argc, argv);
    std::unique_ptr<Model> system;
    std::string system_tag;
    StabilityReport stability;

    std::cout << "\n=== Dynamic Parameters Setup ===\n";
    if (cfg.model_id == 2) {
        const double a = readField("Coeff a", 0.6);
        const double b = readField("Coeff b", 0.5);
        const double delta = readField("Dead-zone delta", 0.2);
        const double y0 = readField("Init y0", 0.0);
        system = std::make_unique<Model2_3>(a, b, delta, y0);
        stability = StabilityAnalyzer::analyzeModel23(a);
        system_tag = "Model 2.3";
    } else if (cfg.model_id == 3) {
        const double a = readField("Coeff a", 0.5);
        const double b = readField("Coeff b", 0.8);
        const double dt = readField("Step dt", 0.1);
        const double y0 = readField("Init y0", 0.0);
        system = std::make_unique<Model3_3>(a, b, dt, y0);
        stability = StabilityAnalyzer::analyzeModel33(a, dt);
        system_tag = "Model 3.3";
    } else {
        const double a1 = readField("Coeff a1", 0.5);
        const double a2 = readField("Coeff a2", 0.2);
        const double b1 = readField("Coeff b1", 0.4);
        const double b2 = readField("Coeff b2", 0.1);
        const double y0 = readField("Init y0", 0.0);
        system = std::make_unique<Model1_8>(a1, a2, b1, b2, y0);
        stability = StabilityAnalyzer::analyzeModel18(a1, a2);
        system_tag = "Model 1.8";
    }

    printStability(stability, cfg.model_id);

    std::ofstream export_file("results.csv");
    if (!export_file.is_open()) {
        std::cerr << "Cannot open export destination 'results.csv'\n";
        return 1;
    }

    export_file << "step,signal,u,y,model_name\n";
    const std::string_view signal_label = SignalGenerator::nameOf(cfg.signal_type);
    std::cout << "\n" << std::string(36, '=') << "\n"
              << " Simulation in progress...\n"
              << std::string(36, '=') << "\n"
              << std::setw(6) << "Tick"
              << std::setw(12) << "Control (u)"
              << std::setw(16) << "Output (y)" << '\n';

    for (int k = 0; k < cfg.total_ticks; ++k) {
        const double input = SignalGenerator::sample(cfg.signal_type, k);
        const double output = system->step(input);
        std::cout << std::setw(6) << k << std::fixed << std::setprecision(4)
                  << std::setw(12) << input << std::setw(16) << output << '\n';
        export_file << k << ',' << signal_label << ',' << input << ','
                    << output << ',' << system_tag << '\n';
    }

    std::cout << "\nData recorded to 'results.csv'.\n";
    return 0;
}
