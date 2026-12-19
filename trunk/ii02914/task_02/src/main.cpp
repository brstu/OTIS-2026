#include "Simulation.h"
#include "Stability.h"
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {
template<class... T>
void readLine(const char* prompt, T&... values) {
    std::cout << prompt;
    std::string line;
    std::getline(std::cin, line);
    std::istringstream fields(line);
    std::string extra;
    if (!(fields >> ... >> values) || fields >> extra || !(std::isfinite(values) && ...)) {
        throw std::invalid_argument("Invalid input. Use spaces and a decimal point.");
    }
}

std::unique_ptr<otis14::Model> selectModel() {
    int choice = 0;
    double a = 0;
    double b = 0;
    double y0 = 0;
    readLine("1 - Linear 1.3\n2 - Relay 2.7\n3 - Decay 3.1\nModel: ", choice);
    if (choice == 1) {
        double a2 = 0;
        readLine("a1 a2 b y0 [example: 0.6 -0.15 0.4 0]: ", a, a2, b, y0);
        otis14::printStability(std::cout, otis14::analyze(a, a2));
        return std::make_unique<otis14::Model1_3>(a, a2, b, y0);
    }
    if (choice == 2) {
        double eps = 0;
        readLine("a b eps y0 [example: 0.75 0.5 0.2 0]: ", a, b, eps, y0);
        return std::make_unique<otis14::Model2_7>(a, b, eps, y0);
    }
    if (choice == 3) {
        double dt = 0;
        readLine("a dt y0 [example: 0.15 0.5 10]: ", a, dt, y0);
        return std::make_unique<otis14::Model3_1>(a, dt, y0);
    }
    throw std::invalid_argument("Choose model 1, 2 or 3");
}
}

int main() {
    try {
        auto model = selectModel();
        int type = 0;
        int n = 0;
        readLine("1 - Step, 2 - Impulse, 3 - Harmonic\nSignal: ", type);
        const auto input = otis14::selectSignal(type);
        readLine("Steps (1..100000): ", n);
        const auto data = otis14::simulate(*model, n, input);
        std::ofstream csv("result.csv");
        std::ofstream chart("plot.svg");
        csv.exceptions(std::ios::failbit | std::ios::badbit);
        chart.exceptions(std::ios::failbit | std::ios::badbit);
        otis14::writeCsv(csv, data);
        otis14::writeChart(chart, data, model->getTitle(), type);
        csv.close();
        chart.close();
        std::cout << "\n" << model->getTitle() << "\n"
                  << std::setw(8) << "k" << std::setw(18) << "u(k)" << std::setw(18) << "y(k+1)" << '\n';
        for (std::size_t k = 0; k < data.size(); ++k) {
            std::cout << std::setw(8) << k << std::setw(18) << data[k].input
                      << std::setw(18) << data[k].output << '\n';
        }
        std::cout << "Saved result.csv and plot.svg\n";
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }
}
