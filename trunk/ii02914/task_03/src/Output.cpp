/** @file Output.cpp
 * @brief Экспорт значений и построение двух графиков с общей осью шагов.
 */
#include "Output.h"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <ostream>
#include <stdexcept>

namespace pid14 {
void writeCsv(std::ostream& out, const Result& r) {
    out << "k,t_k,w,y_k,e_k,u_k,t_next,y_next,e_next,open_next\n"
        << std::setprecision(15);
    const auto dt = period(r.config.kind);
    for (std::size_t k = 0; k < r.rows.size(); ++k) {
        const auto& s = r.rows[k];
        const auto step = static_cast<double>(k);
        out << k << ',' << step * dt << ',' << r.config.target << ',' << s.before
            << ',' << s.error << ',' << s.u << ',' << (step + 1.0) * dt << ','
            << s.after << ',' << r.config.target - s.after << ',' << s.open << '\n';
    }
}

const char* message(Stop stop) {
    switch (stop) {
    case Stop::completed: return "Fixed step count completed";
    case Stop::reached: return "Tolerance reached";
    case Stop::exhausted: return "Step limit reached: target outside tolerance";
    }
    throw std::invalid_argument("Invalid stop reason");
}

namespace {
/// Масштаб одного поля графика. Нуль всегда виден.
struct Axis {
    double top;
    double height;
    double low = 0;
    double high = 0;
    void include(double value) {
        low = std::min(low, value);
        high = std::max(high, value);
    }
    double span() const { return high == low ? 1.0 : high - low; }
    double y(double value) const {
        return top + height * (1 - (value - low) / span());
    }
};

double x(std::size_t k, std::size_t n) {
    const auto intervals = std::max<std::size_t>(n, 1);
    return 102 + 850.0 * static_cast<double>(k) / static_cast<double>(intervals);
}

void grid(std::ostream& out, const Axis& axis, int lines) {
    for (int j = 0; j <= lines; ++j) {
        const double value = axis.low + axis.span() * (double(j) / lines);
        const double y = axis.y(value);
        out << "<path d='M102 " << y << "h850' stroke='#d7e1e9'/>"
            << "<text text-anchor='end' x='90' y='" << y + 5 << "'>"
            << std::setprecision(4) << value << std::setprecision(8) << "</text>\n";
    }
}

void temperature(std::ostream& out, const Result& r, const Axis& axis, bool open) {
    const auto n = r.rows.size();
    const double start = axis.y(r.initial);
    const char* color = open ? "#178253" : "#1259ad";
    out << "<circle cx='102' cy='" << start << "' r='4' fill='" << color << "'/>"
        << "<path fill='none' stroke='" << color << "' stroke-width='3.4' d='M102 " << start;
    for (std::size_t i = 0; i < n; ++i) {
        const auto& s = r.rows[i];
        out << "L" << x(i + 1, n) << ' ' << axis.y(open ? s.open : s.after);
    }
    out << "'/>\n";
}

void action(std::ostream& out, const Result& r, const Axis& axis) {
    const auto n = r.rows.size();
    if (n == 0) {
        out << "<text x='115' y='515'>Управление не потребовалось</text>";
        return;
    }
    out << "<path stroke='#c63838' fill='none' stroke-width='3' d='M102 "
        << axis.y(r.rows.front().u);
    for (std::size_t k = 0; k < n; ++k) {
        out << "V" << axis.y(r.rows[k].u) << "H" << x(k + 1, n);
    }
    out << "'/>\n";
}
}

void writeSvg(std::ostream& out, const Result& r) {
    Axis temp{134, 222};
    Axis signal{450, 124};
    temp.include(r.initial);
    temp.include(r.config.target);
    for (const auto& s : r.rows) {
        temp.include(s.open);
        temp.include(s.after);
        signal.include(s.u);
    }
    out << "<svg xmlns='http://www.w3.org/2000/svg' width='1000' height='640' "
           "viewBox='0 0 1000 640' font-family='Arial,sans-serif' font-size='16' fill='#26394c'>"
           "<rect width='1000' height='640' fill='white'/>"
           "<text x='45' y='45' font-weight='bold' font-size='25'>Модель "
        << label(r.config.kind) << "  ·  Задание " << r.config.target
        << " °C</text><text x='952' text-anchor='end' y='44'>Kp = " << r.config.gains.kp
        << "    Ki = " << r.config.gains.ki << "    Kd = " << r.config.gains.kd
        << "</text><text x='102' y='94' font-weight='bold'>Температура, °C</text>"
           "<text x='344' y='94' fill='#1259ad'>С регулятором</text>"
           "<text x='542' y='94' fill='#178253'>Без регулятора</text>"
           "<path d='M760 88h45' stroke='#536273' stroke-dasharray='7 5' stroke-width='2'/>"
           "<text x='817' y='94'>Задание</text>"
           "<text x='102' y='415' font-weight='bold' fill='#c63838'>Управляющий сигнал u(k)</text>\n"
        << std::setprecision(8);
    grid(out, temp, 4);
    grid(out, signal, 2);
    temperature(out, r, temp, true);
    temperature(out, r, temp, false);
    out << "<path d='M102 " << temp.y(r.config.target)
        << "h850' stroke='#536273' stroke-width='1.8' stroke-dasharray='7 6'/>";
    action(out, r, signal);
    const auto n = r.rows.size();
    const auto count = std::min<std::size_t>(n, 10);
    for (std::size_t j = 0; j <= count; ++j) {
        const auto k = count ? j * n / count : 0;
        out << "<text x='" << x(k, n) << "' y='602' text-anchor='middle'>" << k << "</text>";
    }
    out << "<text x='527' y='630' text-anchor='middle'>Номер шага k</text></svg>\n";
}
}
