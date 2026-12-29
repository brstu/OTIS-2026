/// @file main.cpp
/// @brief Интерактивный и пакетный запуск. CSV содержит измерение после каждого шага.
#include "control.h"
#include <array>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {
template<class T> T number(const std::string& text) {
    std::istringstream input(text);
    T value{};
    if (!(input >> value) || !(input >> std::ws).eof())
        throw std::invalid_argument("Invalid number: " + text);
    return value;
}
void saveCsv(const std::string& path, const Result& result) {
    std::ofstream file(path);
    if (!file)
        throw std::ios_base::failure("Cannot open CSV: " + path);
    file << std::setprecision(std::numeric_limits<double>::max_digits10)
         << "step,time,target,temperature,error,applied\n";
    for (const auto& s : result.samples)
        file << s.k << ',' << s.time << ',' << s.target << ',' << s.temperature
             << ',' << s.error << ',' << s.applied << '\n';
    file.close();
    if (!file)
        throw std::ios_base::failure("Cannot write CSV: " + path);
}

const char* reason(Stop stop) {
    switch (stop) {
        case Stop::Horizon: return "fixed horizon";
        case Stop::Reached: return "tolerance reached";
        case Stop::Limit: return "step limit reached";
        case Stop::Diverged: return "plant diverged";
    }
    return "unknown stop condition";
}
}

/// Выбрать модель и режим, сохранить таблицу и вывести причину остановки.
int main(int argc, char** argv) {
    try {
        std::array<std::string, 9> args{"3","B","2","200","0.02","1","0.8","0.05","result.csv"};
        const std::array<const char*, 9> prompts{"Plant (1=1.4, 2=2.6, 3=3.8)", "Mode (A=fixed, B=tolerance)",
            "Target temperature", "Steps / safety limit", "Tolerance", "Kp", "Ki", "Kd", "Output CSV"};
        if (argc != 1 && argc != 10)
            throw std::invalid_argument("Usage: ii03012_task_03 plant A|B target steps epsilon Kp Ki Kd file.csv");
        for (std::size_t i = 0; i < args.size(); ++i) {
            if (argc == 10) {
                args[i] = argv[i+1];
            } else {
                std::cout << prompts[i] << " [" << args[i] << "]: ";
                std::string line;
                if (!std::getline(std::cin, line))
                    throw std::ios_base::failure("Input interrupted. No CSV written.");
                if (!line.empty()) args[i] = line;
            }
        }
        if (args[1] != "A" && args[1] != "B") throw std::invalid_argument("Choose A or B");
        constexpr double dt = 0.1;
        auto plant = makePlant(number<int>(args[0]), dt);
        const Gains gains{number<double>(args[5]),number<double>(args[6]),number<double>(args[7])};
        const auto result = simulate(*plant, gains, args[1] == "A" ? Mode::Fixed : Mode::Tolerance,
            number<double>(args[2]),number<int>(args[3]),number<double>(args[4]),dt);
        saveCsv(args[8], result);
        const auto& last = result.samples.back();
        std::cout << plant->name() << " | " << reason(result.stop) << " | steps=" << last.k
                  << " | temperature=" << last.temperature << " | error=" << last.error << " | " << args[8] << '\n';
        return result.stop == Stop::Diverged ? 2 : 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
