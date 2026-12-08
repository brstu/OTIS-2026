/**
 * @file main.cpp
 * @brief ЛР №3 (ii02926): замкнутая САУ с дискретным ПИД-регулятором.
 *
 * Порядок работы: выбор объекта (Model 1.7 / 2.9 / 3.1) -> параметры ПИД ->
 * уставка и режим (А: n тактов, Б: до |e| < eps) -> таблица в консоль и
 * файл @c pid_result.csv. Графики строит @c plot.py.
 */
#include <exception>
#include <iostream>

#include "ClosedLoop.h"
#include "ConsoleInput.h"
#include "PidController.h"
#include "PlantMenu.h"

namespace {
constexpr const char* kCsvPath = "pid_result.csv";  ///< Файл с результатами симуляции.
}

/** @brief Точка входа. Возвращает 0 при успехе или отказе пользователя, 1 при ошибке. */
int main() {
    try {
        PlantSetup plant = selectPlant(std::cin, std::cout);
        if (!plant.model) {
            return 0;  // пользователь отказался от неустойчивого объекта
        }

        PidController pid(readPidConfig(std::cin, std::cout));
        const SimParams params = readSimParams(std::cin, std::cout, plant.initialOutput);

        const SimResult result = runClosedLoop(*plant.model, pid, params);

        std::cout << '\n';
        printTable(std::cout, result.rows);
        std::cout << '\n' << describeResult(params, result) << '\n';

        if (!saveCsv(kCsvPath, result.rows)) {
            std::cerr << "Error: cannot write " << kCsvPath << '\n';
            return 1;
        }
        std::cout << "Data saved to " << kCsvPath << '\n'
                  << "Run 'python plot.py' to draw graphs.\n";
        return 0;
    } catch (const InputClosed&) {
        std::cerr << "\nInput stream closed - nothing more to read.\n";
        return 1;
    } catch (const std::exception& ex) {
        std::cerr << "Error: " << ex.what() << '\n';
        return 1;
    }
}
