#include <iostream>
#include <fstream>
#include <iomanip>
#include <memory>
#include <vector>
#include <cmath>
#include "pid.h"
#include "plant.h"

int main() {
    int model_choice;
    std::cout << "Выберите объект управления:\n";
    std::cout << "1 - Линейная модель 1.3\n";
    std::cout << "2 - Нелинейная модель 2.10\n";
    std::cout << "3 - Дифференциальное уравнение 3.2\n";
    std::cout << "Ваш выбор: ";
    std::cin >> model_choice;

    std::unique_ptr<Plant> plant;
    if (model_choice == 1) plant = std::make_unique<Model1_3>();
    else if (model_choice == 2) plant = std::make_unique<Model2_10>();
    else plant = std::make_unique<Model3_2>();

    // ПОШАГОВЫЙ ВВОД ПАРАМЕТРОВ ПИД
    double Kp, Ki, Kd, T0, u_min, u_max;
    std::cout << "\n--- Настройка ПИД-регулятора ---\n";
    std::cout << "Введите Kp: ";
    std::cin >> Kp;
    std::cout << "Введите Ki: ";
    std::cin >> Ki;
    std::cout << "Введите Kd: ";
    std::cin >> Kd;
    std::cout << "Введите шаг квантования T0: ";
    std::cin >> T0;
    std::cout << "Введите минимальное управление u_min: ";
    std::cin >> u_min;
    std::cout << "Введите максимальное управление u_max: ";
    std::cin >> u_max;

    PID pid(Kp, Ki, Kd, T0, u_min, u_max);

    double setpoint;
    std::cout << "\nВведите задающее воздействие w(t): ";
    std::cin >> setpoint;

    int mode;
    std::cout << "\nВыберите режим (1 - Режим А, 2 - Режим Б): ";
    std::cin >> mode;

    int N = 0;
    double eps = 0.0;

    if (mode == 1) {
        std::cout << "Введите количество шагов N: ";
        std::cin >> N;
    } else {
        std::cout << "Введите допустимую ошибку eps: ";
        std::cin >> eps;
    }

    std::ofstream out("simulation_results.csv");
    out << "Time,Setpoint,Output,Control,Error\n";

    double y = 0.0;
    double u = 0.0;
    int k = 0;

    // Вывод заголовка таблицы
    std::cout << "\n" << std::string(65, '-') << "\n";
    std::cout << std::setw(10) << "t" << std::setw(10) << "w" << std::setw(10) << "e(t)"
              << std::setw(10) << "u(t)" << std::setw(10) << "y(t)" << "\n";
    std::cout << std::string(65, '-') << "\n";

    if (mode == 1) {
        for (k = 0; k <= N; ++k) {
            double t = k * T0;
            double e = setpoint - y;

            std::cout << std::fixed << std::setprecision(4)
                      << std::setw(10) << t << std::setw(10) << setpoint 
                      << std::setw(10) << e << std::setw(10) << u 
                      << std::setw(10) << y << "\n";

            out << t << "," << setpoint << "," << y << "," << u << "," << e << "\n";

            u = pid.compute(setpoint, y);
            y = plant->update(u, T0);
        }
    } else if (mode == 2) {
        int max_steps = 10000;
        bool reached = false;

        for (k = 0; k < max_steps; ++k) {
            double t = k * T0;
            double e = setpoint - y;

            std::cout << std::fixed << std::setprecision(4)
                      << std::setw(10) << t << std::setw(10) << setpoint 
                      << std::setw(10) << e << std::setw(10) << u 
                      << std::setw(10) << y << "\n";

            out << t << "," << setpoint << "," << y << "," << u << "," << e << "\n";

            if (std::abs(e) < eps && k > 5) {
                std::cout << "\nУстановившийся режим достигнут на шаге " << k << " (|e| < eps).\n";
                reached = true;
                break;
            }

            u = pid.compute(setpoint, y);
            y = plant->update(u, T0);
        }
        
        if (!reached) std::cout << "\nУстановившийся режим не достигнут.\n";
    }

    out.close();
    std::cout << std::string(65, '-') << "\n";
    std::cout << "Данные сохранены в файл simulation_results.csv\n";
    return 0;
}