#include "Simulation.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <iomanip>
#include <ostream>

namespace otis14 {
namespace {
void curve(std::ostream& out, const Series& data, double Sample::*field,
           double scale, const char* color) {
    const auto intervals = std::max<std::size_t>(2, data.size()) - 1;
    const double dx = 788.0 / static_cast<double>(intervals);
    out << "<g fill='" << color << "' stroke='" << color << "'>"
        << "<polyline fill='none' stroke-width='2.6' points='";
    for (std::size_t k = 0; k < data.size(); ++k) {
        out << 99 + dx * static_cast<double>(k) << ',' << 250 - 152 * (data[k].*field / scale) << ' ';
    }
    out << "'/>";
    if (data.size() <= 65) {
        for (std::size_t k = 0; k < data.size(); ++k) {
            out << "<circle cx='" << 99 + dx * static_cast<double>(k) << "' cy='"
                << 250 - 152 * (data[k].*field / scale) << "' r='3.2'/>";
        }
    }
    out << "</g>\n";
}
}

void writeChart(std::ostream& out, const Series& data, const char* model, int signal) {
    constexpr std::array names{"Step", "Impulse", "Harmonic"};
    double scale = 1;
    for (const auto& row : data) {
        scale = std::max({scale, std::abs(row.input), std::abs(row.output)});
    }
    out << "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 940 470' "
           "font-family='Arial,sans-serif' font-size='15' fill='#243b54'>"
           "<rect width='940' height='470' fill='white'/>"
           "<text x='42' y='49' font-size='24' font-weight='bold'>"
        << model << "  /  " << names.at(static_cast<std::size_t>(signal - 1)) << "</text>"
           "<text x='635' y='49' fill='#b44c19'>Input u(k)</text>"
           "<text x='765' y='49' fill='#006699'>Output y(k+1)</text>\n";
    out << std::setprecision(4);
    for (int i = -2; i <= 2; ++i) {
        const int y = 250 - i * 76;
        out << "<path d='M99 " << y << "h788' stroke='" << (i == 0 ? "#899eaf" : "#dbe5ec")
            << "'/><text x='89' y='" << y + 5 << "' text-anchor='end'>"
            << scale * (i * 0.5) << "</text>\n";
    }
    const auto last = std::max<std::size_t>(1, data.size()) - 1;
    const auto ticks = std::min<std::size_t>(last, 8);
    for (std::size_t i = 0; i <= ticks; ++i) {
        const auto k = ticks ? i * last / ticks : 0;
        const double x = last ? 99 + 788.0 * static_cast<double>(k) / static_cast<double>(last) : 99;
        out << "<text x='" << x << "' y='432' text-anchor='middle'>" << k << "</text>";
    }
    out << "<text x='910' y='432'>k</text>\n" << std::setprecision(7);
    curve(out, data, &Sample::input, scale, "#b44c19");
    curve(out, data, &Sample::output, scale, "#006699");
    out << "</svg>\n";
}
}
