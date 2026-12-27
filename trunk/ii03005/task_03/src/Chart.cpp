/** @file Chart.cpp
 *  @brief Масштабирование осей и построение переходного процесса в SVG.
 */
#include "Chart.h"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <ostream>
#include <sstream>
#include <stdexcept>
#include <string_view>

namespace thermal {
namespace {
constexpr int left = 84;
constexpr int right = 1050;
constexpr int top = 130;
constexpr int bottom = 456;
constexpr auto blue = "#1261b6";
constexpr auto red = "#cf422c";

/// Краткая десятичная запись для подписи деления.
std::string label(double value) {
    std::ostringstream s;
    s << std::setprecision(6) << value;
    return s.str();
}

/// Текстовую метку размещаем относительно заданной точки привязки.
void caption(std::ostream& out, double x, double y, std::string_view text,
             int size = 16, const char* color = "#40546a", const char* anchor = "start") {
    out << "<text x='" << x << "' y='" << y << "' text-anchor='" << anchor
        << "' fill='" << color << "' font-size='" << size << "'>" << text << "</text>\n";
}
} // namespace

void drawChart(std::ostream& out, const Plant& plant, double target,
               const std::vector<Reading>& rows) {
    if (rows.empty()) {
        throw std::invalid_argument("Нет данных для графика");
    }
    double peak = 1.0;
    double low = 0.0;
    for (const auto& row : rows) {
        peak = std::max({peak, row.power, row.temperature});
        low = std::min(low, row.temperature);
    }
    const double unit = std::pow(10.0, std::floor(std::log10((peak-low) / 5.0)));
    const double tick = std::ceil((peak-low) / (5.0 * unit)) * unit;
    low = std::floor(low / tick) * tick;
    const double high = std::ceil(peak / tick) * tick;
    const auto last = rows.size() - 1;
    const double intervals = static_cast<double>(std::max<std::size_t>(last, 1));
    const auto x = [intervals](std::size_t k) {
        return left + (right-left) * static_cast<double>(k) / intervals;
    };
    const auto y = [=](double v) { return bottom - (bottom-top) * (v-low) / (high-low); };

    out << "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 1100 540' "
           "width='1100' height='540' font-family='Segoe UI,Arial,sans-serif'>\n"
           "<title>Температура и управляющее воздействие</title>\n"
           "<rect width='1100' height='540' fill='#ffffff'/>\n"
           "<g font-weight='bold'>";
    caption(out, 42, 47, std::string("Модель ") + plant.name + "   /   Уставка "
            + label(target) + " °C", 28, "#142d49");
    out << "</g>\n";
    caption(out, right, 46, "Шаг " + label(plant.dt) + " с", 18, "#40546a", "end");
    caption(out, left, 92, "●  Температура y, °C", 19, blue);
    caption(out, 350, 92, "━  Управляющее воздействие u, %", 19, red);
    out << std::fixed << std::setprecision(2);
    const auto verticalDivisions = std::lround((high - low) / tick);
    for (long i = 0; i <= verticalDivisions; ++i) {
        const double v = low + static_cast<double>(i) * tick;
        out << "<path stroke='#dae3ed' d='M" << left << " " << y(v) << "H" << right << "'/>\n";
        caption(out, left-14, y(v)+5, label(v), 16, "#40546a", "end");
    }
    const auto divisions = std::min<std::size_t>(10, last);
    for (std::size_t i = 0; i <= divisions; ++i) {
        const auto k = divisions ? (i * last + divisions / 2) / divisions : 0;
        out << "<path stroke='#edf1f7' d='M" << x(k) << " " << top << "V" << bottom << "'/>\n";
        caption(out, x(k), bottom+27, label(static_cast<double>(k) * plant.dt),
                16, "#40546a", "middle");
    }
    caption(out, (left+right)/2, 519, "Время, с", 18, "#223c59", "middle");

    // Мощность u[k] постоянна на интервале (t[k-1], t[k]].
    out << "<path fill='none' stroke='" << red << "' stroke-width='3' d='M"
        << left << " " << y(rows.front().power);
    for (std::size_t k = 1; k < rows.size(); ++k) {
        out << "V" << y(rows[k].power) << "H" << x(k);
    }
    out << "'/>\n<polyline fill='none' stroke='" << blue
        << "' stroke-width='3.5' stroke-linejoin='round' points='";
    for (std::size_t k = 0; k < rows.size(); ++k) {
        out << x(k) << ',' << y(rows[k].temperature) << ' ';
    }
    out << "'/>\n";
    if (!last) {
        out << "<circle cx='" << left << "' cy='" << y(rows.front().power)
            << "' r='7' fill='" << red << "'/>\n";
    }
    const auto stride = last > 45 ? (last + 24) / 25 : 1;
    for (std::size_t k = 0; k < rows.size(); k += stride) {
        out << "<circle cx='" << x(k) << "' cy='" << y(rows[k].temperature)
            << "' r='3.6' fill='" << blue << "' stroke='white'/>\n";
    }
    out << "</svg>\n";
}

} // namespace thermal
