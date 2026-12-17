#include "plot.hpp"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <initializer_list>
#include <limits>
#include <ostream>

namespace otis3 {
namespace {

constexpr double left = 105;
constexpr double right = 865;
constexpr double top = 100;
constexpr double bottom = 490;

struct AxisRange {
    double scale;
    double low;
    double high;
};

AxisRange range(const Trace& trace, const std::vector<double>& openLoop,
                                double target) {
    // Normalize before computing the span so a finite double can always be plotted.
    double scale = std::max(1.0, std::abs(target));
    for (const auto* series : {&trace.output, &trace.control, &openLoop}) {
        for (const double value : *series) {
            scale = std::max(scale, std::abs(value));
        }
    }
    double low = target / scale;
    double high = low;
    for (const auto* series : {&trace.output, &trace.control, &openLoop}) {
        for (const double value : *series) {
            low = std::min(low, value / scale);
            high = std::max(high, value / scale);
        }
    }
    if (high == low) {
        low = std::max(-1.0, low - 0.2);
        high = std::min(1.0, high + 0.2);
    }
    return {scale, low, high};
}

void writeText(std::ostream& out, std::string_view value) {
    for (const char character : value) {
        switch (character) {
        case '&': out << "&amp;"; break;
        case '<': out << "&lt;"; break;
        case '>': out << "&gt;"; break;
        default: out << character; break;
        }
    }
}

} // namespace

void writePlot(std::ostream& out, std::string_view label, const Settings& settings,
               const Trace& trace, const std::vector<double>& openLoop) {
    const auto [scale, low, high] = range(trace, openLoop, settings.target);
    const double dataSpan = high - low;
    const double upper = high + 0.08 * dataSpan;
    const double span = 1.16 * dataSpan;

    const auto steps = std::max<std::size_t>(1, trace.control.size());
    const auto x = [steps](std::size_t k) {
        return left + (right - left) * static_cast<double>(k) / static_cast<double>(steps);
    };
    const auto y = [scale, upper, span](double value) {
        return top + (bottom - top) * ((upper - value / scale) / span);
    };

    out << R"(<svg xmlns="http://www.w3.org/2000/svg" width="920" height="560" viewBox="0 0 920 560" role="img" aria-labelledby="title">)" << '\n'
        << R"(<title id="title">)";
    writeText(out, label);
    out << "</title>\n"
        << R"(<rect width="100%" height="100%" fill="white"/>)" << '\n'
        << R"(<g font-family="Segoe UI, sans-serif" font-size="14" fill="#202932">)" << '\n'
        << R"(<text x="105" y="35" font-size="22" font-weight="600">)";
    writeText(out, label);
    out << "</text>\n"
        << R"(<path d="M 105 67 h26" stroke="#1769aa" stroke-width="3"/><text x="139" y="72">With feedback y</text>)" << '\n'
        << R"(<path d="M 279 67 h26" stroke="#218343" stroke-width="3"/><text x="313" y="72">Without feedback y</text>)" << '\n'
        << R"(<path d="M 487 67 h26" stroke="#c93134" stroke-width="3"/><text x="521" y="72">Control u</text>)" << '\n'
        << R"(<path d="M 641 67 h26" stroke="#48515b" stroke-width="2" stroke-dasharray="7 5"/>)" << '\n'
        << R"(<text x="675" y="72">Target g = )" << settings.target << "</text>\n";

    out << std::setprecision(7);
    for (int tick = 0; tick <= 5; ++tick) {
        const double fraction = static_cast<double>(tick) / 5;
        const double grid = top + fraction * (bottom - top);
        const double gridValue = upper - span * fraction;
        if (std::abs(gridValue) > std::numeric_limits<double>::max() / scale) {
            continue;
        }
        const double labelValue = gridValue * scale;
        out << R"(<path d="M )" << left << ' ' << grid << " H " << right
            << R"(" stroke="#dce4ea"/>)" << '\n'
            << R"(<text x="95" text-anchor="end" y=")" << grid + 4 << R"(">)"
            << std::setprecision(4) << labelValue << "</text>\n" << std::setprecision(7);
    }
    const auto tickCount = static_cast<int>(std::min<std::size_t>(steps, 5));
    const int lastTick = trace.control.empty() ? 0 : tickCount;
    for (int tick = 0; tick <= lastTick; ++tick) {
        const std::size_t k = steps * tick / tickCount;
        const double grid = x(k);
        out << R"(<path d="M )" << grid << ' ' << top << " V " << bottom
            << R"(" stroke="#dce4ea"/>)" << '\n'
            << R"(<text text-anchor="middle" y="514" x=")" << grid << R"(">)"
            << static_cast<double>(k) * settings.dt << "</text>\n";
    }
    out << R"(<path d="M 105 100 V 490 H 865" fill="none" stroke="#536272"/>)" << '\n'
        << R"(<text x="485" y="545" text-anchor="middle">Time t</text>)" << '\n'
        << R"svg(<text x="22" y="295" text-anchor="middle" transform="rotate(-90 22 295)">Output y and control u</text>)svg" << '\n'
        << R"(<path d="M )" << left << ' ' << y(settings.target) << " H " << right
        << R"(" stroke="#48515b" stroke-width="2" stroke-dasharray="7 5"/>)" << '\n';

    const auto writeSeries = [&](const std::vector<double>& values, const char* color) {
        if (values.size() == 1) {
            out << R"(<circle cx=")" << x(0) << R"(" cy=")" << y(values.front())
                << R"(" r="4" fill=")" << color << R"("/>)" << '\n';
            return;
        }
        out << R"(<polyline fill="none" stroke=")" << color
            << R"(" stroke-width="2.5" stroke-linejoin="round" points=")";
        for (std::size_t k = 0; k < values.size(); ++k) {
            out << x(k) << ',' << y(values[k]) << ' ';
        }
        out << R"("/>)" << '\n';
    };

    writeSeries(openLoop, "#218343");
    if (!trace.control.empty()) {
        out << R"(<path fill="none" stroke="#c93134" stroke-width="2" d="M )"
            << x(0) << ' ' << y(trace.control.front());
        for (std::size_t k = 0; k < trace.control.size(); ++k) {
            out << " V " << y(trace.control[k]) << " H " << x(k + 1);
        }
        out << R"("/>)" << '\n';
    }
    writeSeries(trace.output, "#1769aa");
    out << "</g>\n</svg>\n";
}

} // namespace otis3
