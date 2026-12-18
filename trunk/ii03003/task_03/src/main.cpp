/** @file main.cpp @brief Command-line selection of plant, mode and PID parameters. */
#include "export.hpp"
#include <charconv>
#include <iostream>
#include <fstream>
#include <map>
#include <cmath>
#include <cstdlib>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <cctype>

namespace {
void usage() {
    std::cout << "Usage: otis_ii03003_task03 --config <file|->\n"
                 "   or: otis_ii03003_task03 <1|2|3> <fixed|epsilon> <target> <steps>\n"
                 "       <output-stem> [epsilon for epsilon mode] [Kp Ki Kd]\n"
                 "Plants: 1 linear 1.2, 2 nonlinear 2.6, 3 Euler 3.10. dt = 0.1\n";
}

double number(const char* raw) {
    const std::string text(raw);
    std::size_t end = 0;
    const double value = std::stod(text, &end);
    if (end != text.size()) {
        throw std::invalid_argument("Expected number: " + text);
    }
    return value;
}

std::size_t steps(std::string_view text) {
    std::size_t value = 0;
    if (const auto parsed = std::from_chars(text.data(), text.data() + text.size(), value);
        parsed.ec != std::errc{} || parsed.ptr != text.data() + text.size()) {
        throw std::invalid_argument("Expected integer step count");
    }
    return value;
}
std::string trim(std::string_view value) {
    const auto first = value.find_first_not_of(" \t\r");
    if (first == std::string::npos) {
        return {};
    }
    return std::string(value.substr(first, value.find_last_not_of(" \t\r") - first + 1));
}

std::map<std::string, std::string, std::less<>> readSettings(const char* path) {
    std::ifstream file;
    if (std::string(path) != "-") {
        file.open(path);
        if (!file) {
            throw std::ios_base::failure("Cannot open settings file");
        }
    }
    std::istream& input = file.is_open() ? static_cast<std::istream&>(file) : std::cin;
    std::map<std::string, std::string, std::less<>> settings;
    std::string line;
    while (std::getline(input, line)) {
        const auto row = trim(std::string_view(line).substr(0, line.find_first_of("#;")));
        if (row.empty()) {
            continue;
        }
        const auto equals = row.find('=');
        if (equals == std::string::npos ||
            !settings.try_emplace(trim(std::string_view(row).substr(0, equals)), trim(std::string_view(row).substr(equals + 1))).second) {
            throw std::invalid_argument("Invalid or duplicate setting: " + row);
        }
    }
    return settings;
}
std::string readPrompt(const char* key, const std::string& suggested) {
    static const std::map<std::string, std::string, std::less<>> prompts{
        {"plant", "Task (1 = linear, 2 = nonlinear, 3 = Euler, 0 = exit)"},
        {"mode", "Mode (fixed = exact step count, epsilon = stop at tolerance)"},
        {"steps", "Steps or step limit (integer 1..100000)"},
        {"epsilon", "Absolute error tolerance (> 0)"},
        {"dt", "Time step (> 0)"},
        {"target", "Target temperature (>= 0)"},
        {"y0", "y0 (initial temperature)"},
        {"y_previous", "y_previous (temperature before start)"},
        {"u_previous", "u_previous (input before start, 0..3)"},
        {"delay", "Input delay (integer 0..100000)"},
        {"kp", "Kp (proportional gain, >= 0)"},
        {"ki", "Ki (integral gain, >= 0)"},
        {"kd", "Kd (derivative gain, >= 0)"}
    };
    const auto prompt = prompts.find(key);
    std::cout << (prompt == prompts.end() ? key : prompt->second)
              << " [";
    for (const unsigned char ch : suggested) {
        std::cout.put(std::iscntrl(ch) == 0 ? static_cast<char>(ch) : '?');
    }
    std::cout << "]: " << std::flush;
    std::string line;
    if (!std::getline(std::cin, line)) {
        throw std::ios_base::failure("Input ended before all settings were entered");
    }
    line = trim(line);
    return line.empty() ? suggested : line;
}
struct PlantSetup {
    std::unique_ptr<Model> plant;
    Gains gains;
    std::size_t delay;
};

template <typename Setting, typename Numeric>
PlantSetup makePlant(std::string_view plantId, const Setting& setting, const Numeric& numeric) {
    if (plantId == "1") {
        const double a = numeric("a", 0.7);
        const double b = numeric("b", 0.5);
        const auto delay = steps(setting("delay", "2"));
        return {std::make_unique<DelayedLinearModel>(a, b, delay), {0.75, 0.6, 0.01}, delay};
    } else if (plantId == "2") {
        const double a = numeric("a", 0.25);
        const double b = numeric("b", 0.15);
        const double c = numeric("c", 0.6);
        return {std::make_unique<PolynomialNonlinearModel>(a, b, c), {0.35, 0.4, 0.01}, 0};
    } else if (plantId == "3") {
        const double a = numeric("a", 0.7);
        const double b = numeric("b", 0.3);
        return {std::make_unique<OffsetEulerModel>(a, b), {0.9, 0.6, 0.02}, 0};
    } else {
        throw std::invalid_argument("Plant must be 1, 2 or 3");
    }

}
struct Scenario {
    std::unique_ptr<Model> plant;
    Gains gains;
    Config config;
    std::filesystem::path stem;
};

template <typename Setting, typename Numeric>
std::optional<Scenario> readScenario(int argc, char* argv[], bool fromBatch, bool fromFile,
                                     const std::map<std::string, std::string, std::less<>>& settings,
                                     const Setting& setting, const Numeric& numeric) {
    if (!fromFile && argc < 6) {
        throw std::invalid_argument("Too few arguments");
    }
    if (fromBatch) {
        std::cout << "Press Enter to accept the value in brackets. Use a decimal point.\n"
                     "Task models: 1 = linear 1.2, 2 = nonlinear 2.6, 3 = Euler 3.10, 0 = exit.\n"
                     "Modes: fixed or epsilon.\n";
    }
    const std::string plantId = fromFile ? setting("plant", "2") : argv[1];
    if (fromBatch && plantId == "0") {
        std::cout << "Simulation cancelled.\n";
        return std::nullopt;
    }
    if (fromBatch) {
        std::cout << "Press Enter at each prompt to use the tested defaults.\n";
    }
    const std::string mode = fromFile ? setting("mode", "fixed") : argv[2];
    if (mode != "fixed" && mode != "epsilon") {
        throw std::invalid_argument("Mode must be fixed or epsilon");
    }
    const int firstGain = mode == "epsilon" ? 7 : 6;
    if (!fromFile && argc != firstGain && argc != firstGain + 3) {
        throw std::invalid_argument("Check the tolerance and gain arguments");
    }
    auto [plant, gains, delay] = makePlant(plantId, setting, numeric);

    Config config{fromFile ? numeric("target", 1.0) : number(argv[3]),
                  numeric("dt", 0.1),
                  steps(fromFile ? setting("steps", "200") : argv[4]), std::nullopt};
    config.initialOutput = numeric("y0", 0.0);
    config.previousOutput = numeric("y_previous", 0.0);
    config.initialInput = numeric("u_previous", 0.0);
    config.inputDelay = delay;
    if (mode == "epsilon") {
        config.epsilon = fromFile ? numeric("epsilon", 0.01) : number(argv[6]);
    }
    if (fromFile) {
        gains.kp = numeric("kp", gains.kp);
        gains.ki = numeric("ki", gains.ki);
        gains.kd = numeric("kd", gains.kd);
    } else if (argc > firstGain) {
        gains = {number(argv[firstGain]), number(argv[firstGain + 1]), number(argv[firstGain + 2])};
    }

    const std::filesystem::path stem(fromFile ? "results/configured" : argv[5]);
    if (!settings.empty()) {
        throw std::invalid_argument("Unknown or unused setting: " + settings.begin()->first);
    }
    return Scenario{std::move(plant), gains, config, stem};
}
int reportTolerance(const Config& config, const Run& run) {
    if (!config.epsilon.has_value()) {
        return 0;
    }
    std::cout << (run.reachedTolerance ? "[OK] Tolerance reached.\n"
                                      : "[ERROR] Step limit reached before tolerance.\n");
    return run.reachedTolerance ? 0 : 2;
}
} // namespace

/// Parse arguments, run one scenario and write CSV/SVG results.
int main(int argc, char* argv[]) {
    if (argc == 1 || (argc == 2 && std::string(argv[1]) == "--help")) {
        usage();
        return 0;
    }

    try {
        const bool fromBatch = argc == 2 && std::string(argv[1]) == "--batch-settings";
        const bool fromFile = fromBatch || (argc == 3 && std::string(argv[1]) == "--config");
        auto settings = fromFile && !fromBatch ? readSettings(argv[2]) : std::map<std::string, std::string, std::less<>>{};
        const auto setting = [fromBatch, &settings](const char* key, const std::string& fallback) {
            if (fromBatch) {
                const auto name = std::string("OTIS_PID_") + key;
                const char* value = std::getenv(name.c_str());
                const std::string suggested = value && *value ? value : fallback;
                return readPrompt(key, suggested);
            }
            const auto entry = settings.find(key);
            if (entry == settings.end()) {
                return fallback;
            }
            const auto value = entry->second;
            settings.erase(entry);
            return value;
        };
        const auto numeric = [&setting](const char* key, double fallback) {
            const double value = number(setting(key, std::to_string(fallback)).c_str());
            if (!std::isfinite(value)) {
                throw std::invalid_argument(std::string("Non-finite setting: ") + key);
            }
            return value;
        };
        auto scenario = readScenario(argc, argv, fromBatch, fromFile, settings, setting, numeric);
        if (!scenario.has_value()) {
            return 3;
        }
        const auto& [plant, gains, config, stem] = *scenario;
        const auto run = regulate(*plant, gains, config);
        if (stem.has_parent_path()) {
            std::filesystem::create_directories(stem.parent_path());
        }
        exportRun(stem, *plant, config, run);
        const auto& last = run.samples.back();
        std::cout << "Simulation | steps=" << last.step << " | target=" << config.reference
                  << " | output=" << last.output << " | error=" << last.error << '\n';
        return reportTolerance(config, run);
    } catch (const std::exception& error) {
        std::cerr << "[ERROR] " << error.what() << '\n';
        usage();
        return 1;
    }
}
