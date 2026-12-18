#pragma once
#include <string>

namespace Plotter {

/**
 * @brief Проверяет, доступен ли gnuplot в PATH.
 */
bool is_gnuplot_available();

/**
 * @brief Строит график переходного процесса по pid_result.csv.
 * @param csv_file Входной CSV с разделителем ';' (столбцы: t;w;e;u;y).
 * @param png_file Выходной PNG.
 * @param title Заголовок графика.
 * @return true при успехе.
 */
bool plot_results(const std::string& csv_file,
                  const std::string& png_file,
                  const std::string& title = "Переходный процесс с ПИД-регулятором");

}