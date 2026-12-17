#include "control.hpp"
#include "plot.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <shellapi.h>
#endif

namespace {

using namespace otis3;

constexpr double defaultMetricTolerance = 0.05;

std::filesystem::path savePlot(std::string_view title,
                               const Settings& settings, const Trace& trace,
                               const std::vector<double>& baseline) {
    const std::filesystem::path directory(OTIS3_PLOT_DIR);
    std::filesystem::create_directories(directory);
    const auto path = (directory / "simulation.svg").lexically_normal();
    std::ofstream svg(path);
    writePlot(svg, title, settings, trace, baseline);
    svg.close();
    if (!svg) {
        throw std::ios_base::failure("Could not save the SVG plot.");
    }
    return path;
}

std::string stepText(const std::optional<std::size_t>& step) {
    return step ? std::to_string(*step) : "-";
}

void printSummary(const Trace& trace,
                  const Settings& settings, double metricTolerance) {
    const auto metrics = measure(trace, settings.target, metricTolerance);
    std::cout << std::fixed << std::setprecision(6)
              << "Simulation | steps=" << trace.control.size()
              << " | y=" << trace.output.back()
              << " | abs_error=" << metrics.finalError
              << " | overshoot=" << metrics.overshoot
              << " | first_in_band=" << stepText(metrics.firstInBand)
              << " | stayed_in_band_from=" << stepText(metrics.stayedInBandFrom) << '\n';

    switch (trace.reason) {
    case StopReason::fixedSteps:
        std::cout << "Completed the requested number of steps.\n";
        break;
    case StopReason::toleranceReached:
        std::cout << "Tolerance reached.\n";
        break;
    case StopReason::stepLimit:
        std::cout << "Step limit reached. Target tolerance was not reached.\n";
        break;
    }
}

void printTable(const Trace& trace, const Settings& settings) {
    std::cout << '\n' << std::setw(7) << "Step" << std::setw(15) << "Time"
              << std::setw(16) << "Target" << std::setw(16) << "Output"
              << std::setw(16) << "Error" << std::setw(16) << "Control" << '\n';
    std::cout << std::setprecision(8) << std::defaultfloat;
    for (std::size_t k = 0; k < trace.output.size(); ++k) {
        const double y = trace.output[k];
        std::cout << std::setw(7) << k << std::setw(15) << static_cast<double>(k) * settings.dt
                  << std::setw(16) << settings.target << std::setw(16) << y
                  << std::setw(16) << settings.target - y << std::setw(16);
        if (k < trace.control.size()) {
            std::cout << trace.control[k];
        } else {
            std::cout << '-';
        }
        std::cout << '\n';
    }
    std::cout << '\n';
}

template <typename T, typename Predicate>
T readValue(const char* prompt, Predicate isValid) {
    for (std::string line; ; ) {
        std::cout << prompt;
        if (!std::getline(std::cin, line)) {
            throw std::ios_base::failure("Input ended before the configuration was complete.");
        }
        std::istringstream input(line);
        if (T value{}; input >> value && (input >> std::ws).eof() && isValid(value)) {
            return value;
        }
        std::cout << "Invalid value. Use a dot for decimals and check the requested range.\n";
    }
}

double readNumber(const char* prompt) {
    return readValue<double>(prompt, [](double n) { return std::isfinite(n); });
}

double readPositive(const char* prompt) {
    return readValue<double>(prompt, [](double n) { return std::isfinite(n) && n > 0; });
}

std::size_t readSteps(const char* prompt) {
    return static_cast<std::size_t>(readValue<int>(prompt, [](int n) { return n > 0; }));
}

void runInteractive() {
    std::cout << "1 - Model 1.2 (delayed input)\n"
              << "2 - Model 2.7 (relay with hysteresis)\n"
              << "3 - Model 3.5 (Euler integration)\n";
    const int choice = readValue<int>("Choose plant (1-3): ", [](int n) { return n >= 1 && n <= 3; });
    const double dt = readPositive("Sampling interval dt: ");

    std::size_t delay = 0;
    std::unique_ptr<otis::Model> plant;
    std::string_view title;
    if (choice == 3) {
        plant = std::make_unique<otis::DifferentialModel>(readNumber("Plant coefficient b: "), dt);
        title = "Model 3.5 / Closed-loop response";
    } else {
        const double a = readNumber("Plant coefficient a: ");
        const double b = readNumber("Plant coefficient b: ");
        if (choice == 1) {
            delay = readSteps("Input delay k: ");
            plant = std::make_unique<otis::DelayedInputModel>(a, b, delay);
            title = "Model 1.2 / Closed-loop response";
        } else {
            const double threshold = readValue<double>("Relay threshold: ",
                [](double n) { return std::isfinite(n) && n >= 0; });
            plant = std::make_unique<otis::RelayModel>(a, b, threshold);
            title = "Model 2.7 / Closed-loop response";
        }
    }

    const double target = readNumber("Target g: ");
    const double initial = readNumber("Initial output y[0]: ");
    const Gains gains{readNumber("Kp: "), readNumber("Ki: "), readNumber("Kd: ")};
    const double lower = readNumber("Actuator lower limit: ");
    const double upper = readValue<double>("Actuator upper limit: ",
        [lower](double n) { return std::isfinite(n) && n > lower; });
    const Limits limits{lower, upper};
    const auto allowed = [limits](double n) {
        return std::isfinite(n) && n >= limits.lower && n <= limits.upper;
    };
    const History history{readValue<double>("Initial control u[-1]: ", allowed), 0, 0};
    // Assume the same actuator input throughout the delay before step zero.
    std::vector<double> inputs;
    if (history.control != 0) {
        inputs.assign(delay, history.control);
    }

    std::cout << "\n1 - Fixed number of steps (A)\n2 - Stop at error tolerance (B)\n";
    const int mode = readValue<int>("Choose mode (1-2): ", [](int n) { return n == 1 || n == 2; });
    const auto steps = readSteps(mode == 1 ? "Number of steps n: " : "Maximum number of steps: ");
    std::optional<double> tolerance;
    if (mode == 2) {
        tolerance = readPositive("Absolute error tolerance: ");
    }
    const double stepInput = readValue<double>("Open-loop step amplitude (within actuator limits): ",
        allowed);

    const Settings settings{target, initial, dt, steps, tolerance};
    const auto trace = simulate(*plant, Pid(gains, dt, limits, history), settings, inputs);
    printTable(trace, settings);
    printSummary(trace, settings, tolerance.value_or(defaultMetricTolerance));
    const auto baseline = simulateOpenLoop(*plant, initial, stepInput, trace.control.size(), inputs);
    const auto path = savePlot(title, settings, trace, baseline);
    std::cout << "SVG: " << path.string() << '\n';
#ifdef _WIN32
    const auto result = ShellExecuteW(nullptr, L"open", path.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    if (reinterpret_cast<INT_PTR>(result) <= 32) {
        std::cerr << "Could not open the graph automatically. Open the SVG above manually.\n";
    }
#endif
}

} // namespace

/** Runs interactive control simulation. */
int main() {
    try {
        std::cout << "OTIS Laboratory 3 | ii03010 | Variant 21\n\n";
        runInteractive();
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
