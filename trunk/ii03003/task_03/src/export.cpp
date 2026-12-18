/** @file export.cpp @brief CSV and SVG generation without runtime dependencies. */
#include "export.hpp"
#include <algorithm>
#include <fstream>
#include <iomanip>
#include <locale>
#include <stdexcept>

namespace {
struct PlotAxes {
    double minimum;
    double maximum;
    double lastStep;
};

struct PlotStyle {
    const char* suffix;
    const char* label;
    const char* color;
};

template <typename Value>
void writePlot(const std::filesystem::path& stem, const Model& model, const Config& c,
               const Run& run, PlotAxes axes, PlotStyle style, const Value& valueAt) {
    const auto& [minimum, maximum, lastStep] = axes;
    const auto& [suffix, label, color] = style;
    const auto x = [lastStep](double step) { return 84 + 720 * step / lastStep; };
    auto path = stem;
    path += suffix;
    std::ofstream plot(path);
    plot.imbue(std::locale::classic());
    const auto scale = [minimum, maximum](double value) {
        return 320 - 230 * (value - minimum) / (maximum - minimum);
    };
    plot << R"svg(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 860 396">
)svg"
         << R"svg(<rect width="860" height="396" fill="white"/>
)svg"
         << R"svg(<g font-family="sans-serif" fill="#17233a">
)svg"
         << R"svg(<text x="84" y="34" font-size="23">)svg" << label << "</text>\n"
         << R"svg(<text x="84" y="62">)svg" << model.title() << " | target "
         << c.reference << "</text>\n";
    for (int tick = 0; tick <= 4; ++tick) {
        const double level = minimum + (maximum - minimum) * tick / 4.0;
        const double step = lastStep * tick / 4.0;
        plot << R"svg(<path stroke="#dce3ed" d="M84 )svg" << scale(level) << R"svg( H804"/>
)svg"
             << R"svg(<text x="74" y=")svg" << scale(level) + 4
             << R"svg(" text-anchor="end">)svg" << level << "</text>\n"
             << R"svg(<text x=")svg" << x(step) << R"svg(" y="351" text-anchor="middle">)svg"
             << step * c.dt << "</text>\n";
    }
    plot << R"svg(<text x="444" y="378" text-anchor="middle">Simulation time</text>
)svg"
         << R"svg(<polyline fill="none" stroke=")svg" << color << R"svg(" stroke-width="2.3" points=")svg";
    for (const auto& sample : run.samples) {
        plot << x(static_cast<double>(sample.step)) << ',' << scale(valueAt(sample)) << ' ';
    }
    const auto& last = run.samples.back();
    plot << R"svg("/>
<circle r="3" fill=")svg" << color << R"svg(" cx=")svg" << x(static_cast<double>(last.step))
         << R"svg(" cy=")svg" << scale(valueAt(last)) << R"svg("/>
</g></svg>
)svg";
    plot.close();
    if (!plot) {
        throw std::ios_base::failure("Could not write plot: " + path.string());
    }
}
} // namespace

void exportRun(const std::filesystem::path& stem, const Model& model, const Config& c, const Run& run) {
    auto csvPath = stem;
    auto svgPath = stem;
    csvPath += ".csv";
    svgPath += ".svg";
    std::ofstream csv(csvPath);
    std::ofstream svg(svgPath);
    csv.imbue(std::locale::classic());
    svg.imbue(std::locale::classic());
    if (!csv || !svg) {
        throw std::ios_base::failure("Cannot create the CSV or SVG");
    }

    csv << "step,time,reference,output,error,previous_control,open_loop\n" << std::setprecision(15);
    double low = 0.0;
    double high = std::max(0.1, c.reference);
    for (const auto& s : run.samples) {
        csv << s.step << ',' << static_cast<double>(s.step) * c.dt << ',' << c.reference << ',' << s.output
            << ',' << s.error << ',' << s.control << ',' << s.openLoop << '\n';
        low = std::min({low, s.output, s.openLoop});
        high = std::max({high, s.output, s.openLoop});
    }
    const auto lastStep = static_cast<double>(std::max<std::size_t>(1, run.samples.back().step));
    const auto x = [lastStep](double step) { return 84 + 720 * step / lastStep; };
    const auto y = [low, high](double value) { return 278 - 190 * ((value - low) / (high - low)); };
    const auto actuatorY = [](double value) { return 430 - 100 * value / 3.0; };

    svg << R"svg(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 860 484">
)svg"
        << R"svg(<rect width="860" height="484" fill="white"/>
)svg"
        << R"svg(<g font-family="sans-serif" fill="#17233a">
)svg"
        << R"svg(<text x="84" y="32" font-size="23">)svg" << model.title()
        << " | target " << c.reference << "</text>\n"
        << R"svg(<text x="84" y="60" fill="#1756ab">PID output</text>)svg"
        << R"svg(<text x="235" y="60" fill="#16815c">Open loop (u=1)</text>)svg"
        << R"svg(<text x="420" y="60">Target (dashed)</text>)svg"
        << R"svg(<text x="610" y="60" fill="#b6382f">Control input</text>
)svg";
    for (int tick = 0; tick <= 4; ++tick) {
        const double value = low + (high - low) * tick / 4.0;
        svg << R"svg(<path stroke="#dce3ed" d="M84 )svg" << y(value) << R"svg( H804"/>)svg"
            << R"svg(<text x="74" y=")svg" << y(value) + 4 << R"svg(" text-anchor="end">)svg"
            << std::setprecision(4) << value << "</text>\n";
        const double step = lastStep * tick / 4.0;
        svg << R"svg(<text x=")svg" << x(step) << R"svg(" y="454" text-anchor="middle">)svg"
            << step * c.dt << "</text>\n";
    }
    for (int tick = 0; tick <= 3; ++tick) {
        svg << R"svg(<path stroke="#dce3ed" d="M84 )svg" << actuatorY(tick) << R"svg( H804"/>)svg"
            << R"svg(<text x="74" y=")svg" << actuatorY(tick) + 4 << R"svg(" text-anchor="end">)svg"
            << tick << "</text>\n";
    }
    svg << R"svg(<text x="444" y="477" text-anchor="middle">Simulation time</text>
)svg"
        << R"svg(<path stroke="#526174" stroke-dasharray="7 5" d="M84 )svg"
        << y(c.reference) << R"svg( H804"/>
)svg";
    const auto draw = [&](const char* color, double Sample::*member, const auto& scale) {
        svg << R"svg(<polyline fill="none" stroke=")svg" << color << R"svg(" stroke-width="2.3" points=")svg";
        for (const auto& s : run.samples) {
            svg << x(static_cast<double>(s.step)) << ',' << scale(s.*member) << ' ';
        }
        svg << R"svg("/>
)svg";
        const auto& last = run.samples.back();
        svg << R"svg(<circle r="3" fill=")svg" << color << R"svg(" cx=")svg" << x(static_cast<double>(last.step))
            << R"svg(" cy=")svg" << scale(last.*member) << R"svg("/>
)svg";
    };
    draw("#16815c", &Sample::openLoop, y);
    draw("#1756ab", &Sample::output, y);
    draw("#b6382f", &Sample::control, actuatorY);
    svg << "</g></svg>\n";
    csv.close();
    svg.close();
    if (!csv || !svg) {
        throw std::ios_base::failure("Could not finish writing the reports");
    }

    writePlot(stem, model, c, run, {low, high, lastStep}, {"_pid.svg", "PID output", "#1756ab"},
              [](const Sample& sample) { return sample.output; });
    writePlot(stem, model, c, run, {low, high, lastStep}, {"_target.svg", "Target", "#526174"},
              [&c](const Sample&) { return c.reference; });
    writePlot(stem, model, c, run, {low, high, lastStep}, {"_open_loop.svg", "Open-loop output (u=1)", "#16815c"},
              [](const Sample& sample) { return sample.openLoop; });
    writePlot(stem, model, c, run, {0.0, 3.0, lastStep}, {"_control.svg", "Control input", "#b6382f"},
              [](const Sample& sample) { return sample.control; });

}
