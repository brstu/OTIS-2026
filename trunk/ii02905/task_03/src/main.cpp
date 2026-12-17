
#include <iostream>
#include <memory>
#include <limits>
#include <cstdlib>
#include <clocale>

#include "Model15.h"
#include "CSVWriter.h"
#include "Model27.h"
#include "Model39.h"
#include "Simulation.h"

using namespace std;

int main()
{
    system("chcp 65001 > nul");
    setlocale(LC_ALL, ".UTF8");

    int modelChoice;
    int mode;

    double setpoint;
    double kp, ki, kd;

    cout << "=== Система автоматического управления ===\n\n";

    cout << "Выберите математическую модель:\n";
    cout << "1. Модель 1.5\n";
    cout << "2. Модель 2.7\n";
    cout << "3. Модель 3.9\n";
    cout << "Ваш выбор: ";
    cin >> modelChoice;

    cout << "\nВведите заданное значение: ";
    cin >> setpoint;

    cout << "\nВведите коэффициенты ПИД-регулятора:\n";
    cout << "Kp: ";
    cin >> kp;
    cout << "Ki: ";
    cin >> ki;
    cout << "Kd: ";
    cin >> kd;

    cout << "\nВыберите режим моделирования:\n";
    cout << "1. Фиксированное количество шагов\n";
    cout << "2. До достижения заданной точности\n";
    cout << "Ваш выбор: ";
    cin >> mode;

    unique_ptr<Model> model;

    switch (modelChoice)
    {
    case 1:
        model = make_unique<Model15>(
            0.0, 0.6, 0.2, 0.5, 2, 10000
        );
        break;

    case 2:
        model = make_unique<Model27>(
            0.0, 0.8, 0.7, 0.2
        );
        break;

    case 3:
        model = make_unique<Model39>(
            0.0, 1.0, 0.1
        );
        break;

    default:
        cout << "Неверный номер модели.\n";
        return 1;
    }

    PIDController pid(kp, ki, kd);

    Simulation simulation(
        move(model),
        pid,
        0.1
    );

    if (mode == 1)
    {
        int steps;

        cout << "\nВведите количество шагов: ";
        cin >> steps;

        simulation.runFixedSteps(setpoint, steps);
    }
    else if (mode == 2)
    {
        double epsilon;
        int maxSteps;

        cout << "\nВведите точность: ";
        cin >> epsilon;

        cout << "Введите максимальное количество шагов: ";
        cin >> maxSteps;

        simulation.runUntilError(
            setpoint,
            epsilon,
            maxSteps
        );
    }
    else
    {
        cout << "Неверный режим моделирования.\n";
        return 1;
    }

    CSVWriter::save("results.csv", simulation.getResults());

    cout << "\nРезультаты сохранены в файл results.csv\n";

    const auto& results = simulation.getResults();

    cout << "\nРезультаты моделирования:\n\n";

    cout << "Шаг\tВремя\tЗадание\tВыход\tОшибка\tУправление\n";

    for (const auto& result : results)
    {
        cout << result.step << '\t'
             << result.time << '\t'
             << result.setpoint << '\t'
             << result.output << '\t'
             << result.error << '\t'
             << result.control << '\n';
    }

    cout << "\nВсего выполнено шагов: "
         << results.size() << '\n';

    if (!results.empty())
    {
        cout << "Итоговая ошибка: "
             << results.back().error << '\n';
    }

    return 0;
}
