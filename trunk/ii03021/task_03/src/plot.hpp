/**
 * @file plot.hpp
 * @brief Построение графика результатов симуляции (самодостаточный HTML с SVG).
 */
#pragma once

#include <string>

#include "simulation.hpp"

namespace pidlab {

/**
 * @brief Построить один объединённый SVG-график: y(t) и уставка w (левая ось), u(t) (правая ось).
 * @param result результаты симуляции
 * @param title  заголовок графика
 * @return строка с SVG-разметкой
 */
std::string renderSvg(const SimResult& result, const std::string& title);

/**
 * @brief Записать график в HTML-файл (его можно открыть в любом браузере).
 * @return true при успешной записи
 */
bool writePlotHtml(const SimResult& result, const std::string& title, const std::string& path);

/**
 * @brief Открыть файл в программе по умолчанию (браузер).
 * @return true, если команда запуска выполнена
 */
bool openInBrowser(const std::string& path);

}  // namespace pidlab
