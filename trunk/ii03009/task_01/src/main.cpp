#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <vector>

#include "InputSignal.h"
#include "Model1_8.h"
#include "Model2_10.h"
#include "Model3_2.h"

#ifdef _WIN32
#include <windows.h>
#endif

namespace {

struct SimRow {
    int tau;
    double input;
    double output;
};

double readDouble(const char* prompt) {
    double value = 0.0;
    std::cout << prompt;
    std::cin >> value;
    return value;
}

std::unique_ptr<PlantModel> createSelectedModel(int selection) {
    if (selection == 1) {
        std::cout << "\nПараметры для Model 1.8:\n";
        const double a1 = readDouble("a1 = ");
        const double a2 = readDouble("a2 = ");
        const double b1 = readDouble("b1 = ");
        const double b2 = readDouble("b2 = ");
        return std::make_unique<Model1_8>(a1, a2, b1, b2);
    }
    if (selection == 2) {
        std::cout << "\nПараметры для Model 2.10:\n";
        const double a = readDouble("a = ");
        const double b = readDouble("b = ");
        return std::make_unique<Model2_10>(a, b);
    }
    std::cout << "\nПараметры для Model 3.2:\n";
    const double b = readDouble("b = ");
    return std::make_unique<Model3_2>(b);
}

SignalKind selectSignalKind(int code) {
    switch (code) {
        case 2:
            return SignalKind::ImpulseSignal;
        case 3:
            return SignalKind::HarmonicSignal;
        default:
            return SignalKind::StepSignal;
    }
}

void writeCsv(const std::string& path, const std::vector<SimRow>& rows) {
    std::ofstream file(path);
    file << "tau,u,y\n";
    for (const SimRow& row : rows) {
        file << row.tau << ',' << row.input << ',' << row.output << '\n';
    }
}

}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
#endif

    std::cout << "OTIS-2026 | ЛР №1 | Вариант 8 (ii03009)\n\n";
    std::cout << "Доступные модели:\n"
              << "  1) Model 1.8 (ARX linear)\n"
              << "  2) Model 2.10 (tanh smoothing)\n"
              << "  3) Model 3.2 (constant drive)\n"
              << "Выбор: ";

    int modelOption = 0;
    std::cin >> modelOption;
    std::unique_ptr<PlantModel> activeModel = createSelectedModel(modelOption);

    std::cout << "\nВходной сигнал:\n"
              << "  1) ступенчатый\n"
              << "  2) импульсный\n"
              << "  3) гармонический\n"
              << "Выбор: ";

    int signalOption = 0;
    std::cin >> signalOption;
    const SignalKind signalKind = selectSignalKind(signalOption);

    const double gain = readDouble("\nАмплитуда A = ");
    std::cout << "Число тактов n = ";
    int stepCount = 10;
    std::cin >> stepCount;
    readDouble("Начальное состояние y0 = ");

    std::cout << "\nВыбрана: " << activeModel->title() << "\n\n";
    std::cout << std::left
              << std::setw(10) << "tau"
              << std::setw(16) << "u"
              << std::setw(16) << "y" << '\n';
    std::cout << std::string(42, '-') << '\n';

    std::vector<SimRow> history;
    history.reserve(stepCount > 0 ? static_cast<size_t>(stepCount) : 0);

    double uLag1 = 0.0;
    double uLag2 = 0.0;

    for (int step = 1; step <= stepCount; ++step) {
        const double uVal = SignalGenerator::evaluate(signalKind, step, gain);
        const double yVal = activeModel->advance(uVal, uLag1, uLag2);

        uLag2 = uLag1;
        uLag1 = uVal;

        history.push_back(SimRow{step, uVal, yVal});

        std::cout << std::left
                  << std::setw(10) << step
                  << std::setw(16) << std::defaultfloat << uVal
                  << std::setw(16) << std::defaultfloat << yVal << '\n';
    }

    writeCsv("doc/results.csv", history);
    std::cout << "\nФайл doc/results.csv обновлён.\n";
    return 0;
}