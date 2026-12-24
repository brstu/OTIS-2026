#include "simulation.hpp"

#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>

int parseInt(const char* value) {
    std::size_t end;
    const int number = std::stoi(value, &end);
    if (value[end] != '\0') throw std::invalid_argument("Expected an integer");
    return number;
}

double parseDouble(const char* value) {
    std::size_t end;
    const double number = std::stod(value, &end);
    if (value[end] != '\0') throw std::invalid_argument("Expected a number");
    return number;
}

void printResult(const Result& result) {
    const auto& gains = result.gains;
    const auto& metrics = result.metrics;
    std::cout << "{\"name\":\"" << gains.name << "\",\"gains\":["
              << gains.kp << ',' << gains.ki << ',' << gains.kd << "],\"baseline\":"
              << metrics.baseline << ",\"drop\":" << metrics.maximumDrop
              << ",\"finalError\":" << metrics.finalError << ",\"recoverySteps\":";
    if (metrics.recoverySteps) {
        std::cout << *metrics.recoverySteps;
    } else {
        std::cout << "null";
    }
    std::cout << ",\"samples\":[";
    const char* separator = "";
    for (const auto& sample : result.samples) {
        std::cout << separator << '[' << sample.temperature << ',' << sample.control << ']';
        separator = ",";
    }
    std::cout << "]}";
}

int main(int argc, char* argv[]) {
    try {
        if (argc != 7) throw std::invalid_argument("Expected six experiment parameters");
        const std::string mode = argv[1];
        if (mode != "temporary" && mode != "permanent") {
            throw std::invalid_argument("Unknown cooling scenario");
        }

        const Experiment experiment{
            mode == "temporary" ? Cooling::temporary : Cooling::permanent,
            parseDouble(argv[2]), parseDouble(argv[3]), parseInt(argv[4]),
            parseInt(argv[5]), parseInt(argv[6]),
        };
        const auto results = compareControllers(experiment);

        std::cout << std::setprecision(12)
                  << "{\"setpoint\":" << experiment.setpoint
                  << ",\"start\":" << experiment.start
                  << ",\"end\":" << experiment.coolingEnd()
                  << ",\"steps\":" << experiment.steps
                  << ",\"strength\":" << experiment.strength << ",\"runs\":[";
        for (std::size_t i = 0; i < results.size(); ++i) {
            if (i > 0) std::cout << ',';
            printResult(results[i]);
        }
        std::cout << "]}\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
