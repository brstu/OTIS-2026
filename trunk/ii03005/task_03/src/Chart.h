/** @file Chart.h
 *  @brief Построение общего графика температуры и мощности.
 */
#pragma once

#include "Feedback.h"
#include <iosfwd>

namespace thermal {

/// Записывает две серии из одной таблицы на общих осях в формате SVG.
void drawChart(std::ostream& out, const Plant& plant, double target,
               const std::vector<Reading>& rows);

} // namespace thermal
