#include <cstdlib>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>

#ifdef _WIN32
#include <windows.h>
#endif

#include "models.hpp"
#include "simulation.hpp"

namespace {
class InputEndedError final : public std::runtime_error {
public:
    InputEndedError()
        : std::runtime_error("Ввод завершен до получения всех параметров") {}
};

double readDouble(const std::string& prompt) {
    for (;;) {
        std::cout << prompt;
        if (double value = 0.0; std::cin >> value && std::isfinite(value)) {
            return value;
        }
        if (std::cin.eof()) {
            throw InputEndedError();
        }
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Введите конечное число.\n";
    }
}

int readInt(const std::string& prompt, int minimum, int maximum) {
    for (;;) {
        std::cout << prompt;
        if (int value = 0;
            std::cin >> value && value >= minimum && value <= maximum) {
            return value;
        }
        if (std::cin.eof()) {
            throw InputEndedError();
        }
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Введите целое число от " << minimum << " до " << maximum
                  << ".\n";
    }
}

std::unique_ptr<Model> makeModel() {
    std::cout << "Объект управления:\n"
              << "1 - линейная модель 1.9\n"
              << "2 - нелинейная модель 2.9\n"
              << "3 - дифференциальное уравнение 3.9\n";
    const int choice = readInt("Выбор: ", 1, 3);

    if (choice == 1) {
        std::cout << "Коэффициенты линейной модели:\n";
        const double a1 = readDouble("a1 = ");
        const double a2 = readDouble("a2 = ");
        const double a3 = readDouble("a3 = ");
        const double b1 = readDouble("b1 = ");
        std::cout << "Начальные значения состояния y(0), y(-1), y(-2):\n";
        const double y0 = readDouble("y(0) = ");
        const double yMinus1 = readDouble("y(-1) = ");
        const double yMinus2 = readDouble("y(-2) = ");
        return std::make_unique<LinearModel19>(a1, a2, a3, b1, y0,
                                                yMinus1, yMinus2);
    }
    if (choice == 2) {
        std::cout << "Коэффициенты нелинейной модели:\n";
        const double a = readDouble("a = ");
        const double b = readDouble("b = ");
        const double y0 = readDouble("Начальное значение y(0) = ");
        return std::make_unique<NonlinearModel29>(a, b, y0);
    }

    std::cout << "Параметры дифференциального уравнения:\n";
    const double b = readDouble("b = ");
    const double dt = readDouble("Шаг интегрирования dt = ");
    if (dt <= 0.0) {
        throw std::invalid_argument("Шаг интегрирования dt должен быть положительным");
    }
    const double y0 = readDouble("Начальное значение y(0) = ");
    return std::make_unique<DiffEqModel39>(b, dt, y0);
}

bool writeCsv(const SimulationResult& result, const std::string& filename) {
    std::ofstream csv(filename);
    if (!csv) {
        std::cerr << "Ошибка: не удалось создать файл " << filename << '\n';
        return false;
    }

    csv << "step,setpoint,error,control,output\n"
        << std::setprecision(12);
    for (const SimulationRow& row : result.rows) {
        csv << row.step << ',' << row.setpoint << ',' << row.error << ','
            << row.control << ',' << row.output << '\n';
    }
    return static_cast<bool>(csv);
}
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
#endif

    try {
        std::cout << "Система управления с ПИД-регулятором, ЛР3, вариант 8\n";
        std::unique_ptr<Model> model = makeModel();

        std::cout << "Настройка ПИД-регулятора:\n";
        const double kp = readDouble("Kp = ");
        const double ki = readDouble("Ki = ");
        const double kd = readDouble("Kd = ");
        const double pidDt = readDouble("Шаг регулятора dt = ");
        const double minimumControl = readDouble("Минимальное управление u_min = ");
        const double maximumControl = readDouble("Максимальное управление u_max = ");
        PidController controller(kp, ki, kd, pidDt, minimumControl,
                                 maximumControl);

        const double setpoint = readDouble("Заданное значение w = ");
        std::cout << "Режим симуляции:\n"
                  << "1 - фиксированное число шагов\n"
                  << "2 - до сходимости (ошибка ниже допуска несколько шагов подряд)\n";
        const int mode = readInt("Выбор: ", 1, 2);

        Simulation simulation(*model, controller);
        SimulationResult result{{}, false};
        if (mode == 1) {
            const int steps = readInt("Количество шагов: ", 1, 1000000);
            result = simulation.runFixedSteps(setpoint, steps);
        } else {
            const double tolerance = readDouble("Допуск ошибки epsilon = ");
            const int maximumSteps = readInt("Максимум шагов: ", 1, 1000000);
            result = simulation.runUntilConverged(setpoint, tolerance,
                                                  maximumSteps);
        }

        std::cout << std::fixed << std::setprecision(6)
                  << " шаг |       w |       e |       u |       y\n";
        for (const SimulationRow& row : result.rows) {
            std::cout << std::setw(5) << row.step << " | "
                      << std::setw(7) << row.setpoint << " | "
                      << std::setw(7) << row.error << " | "
                      << std::setw(7) << row.control << " | "
                      << std::setw(7) << row.output << '\n';
        }
        if (result.rows.empty()) {
            std::cerr << "Ошибка: симуляция не сформировала результатов.\n";
            return EXIT_FAILURE;
        }

        const SimulationRow& finalRow = result.rows.back();
        if (mode == 2) {
            std::cout << (result.converged
                              ? "Сходимость подтверждена: "
                              : "Сходимость не достигнута за заданное число шагов: ");
        } else {
            std::cout << "Симуляция завершена. ";
        }
        std::cout << "y = " << finalRow.output << ", |e| = "
                  << std::abs(finalRow.error) << '\n';
        if (!writeCsv(result, "pid_result.csv")) {
            return EXIT_FAILURE;
        }
        std::cout << "Результаты записаны в pid_result.csv\n";
        std::cout << "График будет построен скриптом plot.py после завершения.\n";
    } catch (const std::exception& error) {
        std::cerr << "Ошибка: " << error.what() << '\n';
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
