/** @file main.cpp
 * @brief Выбор объекта, режима и коэффициентов из консоли.
 */
#include "Output.h"
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>

namespace {
template<class... Args>
void input(const char* prompt, Args&... values) {
    std::cout << prompt;
    std::string line;
    std::string extra;
    std::getline(std::cin, line);
    std::istringstream fields(line);
    if (!(fields >> ... >> values) || fields >> extra) {
        throw std::invalid_argument("Invalid input. Separate numbers by spaces and use a decimal point.");
    }
}

pid14::Experiment settings() {
    pid14::Experiment c;
    int id = 0;
    input("1 - Linear 1.3 | 2 - Relay 2.7 | 3 - Decay 3.1\nModel: ", id);
    if (id < 1 || id > 3) {
        throw std::invalid_argument("Choose model 1, 2 or 3");
    }
    c.kind = static_cast<pid14::Kind>(id);
    if (c.kind == pid14::Kind::relay) {
        std::cout << "Relay output is bounded by +/-2. Try a target of 2.\n";
    } else if (c.kind == pid14::Kind::decay) {
        std::cout << "Free decay from 10. This plant ignores u. Try a target of 0.\n";
    }
    input("Target temperature: ", c.target);
    char mode = 0;
    input("A - fixed length | B - until tolerance\nMode: ", mode);
    if (mode == 'B' || mode == 'b') {
        c.mode = pid14::Mode::tolerance;
        input("Tolerance (e.g. 0.1): ", c.epsilon);
        input("Maximum number of steps: ", c.steps);
    } else if (mode == 'A' || mode == 'a') {
        input("Number of steps: ", c.steps);
    } else {
        throw std::invalid_argument("Choose A or B");
    }
    int option = 0;
    input("1 - default PID (1 1 0.2) | 2 - manual gains: ", option);
    if (option == 2) {
        input("Kp Ki Kd: ", c.gains.kp, c.gains.ki, c.gains.kd);
    } else if (option != 1) {
        throw std::invalid_argument("Choose 1 or 2");
    }
    return c;
}

void save(const pid14::Result& r) {
    std::ofstream csv("result.csv");
    std::ofstream svg("plot.svg");
    csv.exceptions(std::ios::failbit | std::ios::badbit);
    svg.exceptions(std::ios::failbit | std::ios::badbit);
    pid14::writeCsv(csv, r);
    pid14::writeSvg(svg, r);
    csv.close();
    svg.close();
}

void print(const pid14::Result& r) {
    std::cout << "\n     k         y(k)         e(k)         u(k)       y(k+1)       e(k+1)    open(k+1)\n";
    for (std::size_t k = 0; k < r.rows.size(); ++k) {
        const auto& s = r.rows[k];
        std::cout << std::setw(6) << k << std::setw(13) << s.before << std::setw(13)
                  << s.error << std::setw(13) << s.u << std::setw(13) << s.after
                  << std::setw(13) << r.config.target - s.after << std::setw(13) << s.open << '\n';
    }
    std::cout << pid14::message(r.stop) << "\nSteps: " << r.rows.size()
              << "   y: " << r.finalValue() << "   |e|: " << std::abs(r.config.target - r.finalValue())
              << "\nSaved result.csv and plot.svg\n";
}
}

/// Запуск с ключом --demo повторяет первый опыт из отчёта.
int main(int argc, char* argv[]) {
    try {
        const bool demo = argc == 2 && std::string_view(argv[1]) == "--demo";
        const auto r = pid14::simulate(demo ? pid14::Experiment{} : settings());
        save(r);
        print(r);
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }
}
