/** @file export.cpp @brief CSV and SVG generation without runtime dependencies. */
#include "export.hpp"
#include <algorithm>
#include <fstream>
#include <iomanip>
#include <locale>
#include <stdexcept>

void exportRun(const std::filesystem::path& stem, const Model& model, const Config& c, const Run& run) {
    auto csvPath = stem;
    auto svgPath = stem;
    csvPath += ".csv";
    svgPath += ".svg";
    std::ofstream csv(csvPath), svg(svgPath);
    csv.imbue(std::locale::classic());
    svg.imbue(std::locale::classic());
    if (!csv || !svg) {
        throw std::runtime_error("Cannot create the CSV or SVG");
    }

    csv << "step,time,reference,output,error,previous_control,open_loop\n" << std::setprecision(15);
    double low = 0.0;
    double high = std::max(0.1, c.reference);
    for (const auto& s : run.samples) {
        csv << s.step << ',' << s.step * c.dt << ',' << c.reference << ',' << s.output
            << ',' << s.error << ',' << s.control << ',' << s.openLoop << '\n';
        low = std::min({low, s.output, s.openLoop});
        high = std::max({high, s.output, s.openLoop});
    }
    const double lastStep = static_cast<double>(std::max<std::size_t>(1, run.samples.back().step));
    const auto x = [lastStep](double step) { return 84 + 720 * step / lastStep; };
    const auto y = [low, high](double value) { return 278 - 190 * ((value - low) / (high - low)); };
    const auto actuatorY = [](double value) { return 430 - 100 * value / 3.0; };

    svg << "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 860 484\">\n"
        << "<rect width=\"860\" height=\"484\" fill=\"white\"/>\n"
        << "<g font-family=\"sans-serif\" fill=\"#17233a\">\n"
        << "<text x=\"84\" y=\"32\" font-size=\"23\">" << model.title()
        << " | target " << c.reference << "</text>\n"
        << "<text x=\"84\" y=\"60\" fill=\"#1756ab\">PID output</text>"
        << "<text x=\"235\" y=\"60\" fill=\"#16815c\">Open loop (u=1)</text>"
        << "<text x=\"420\" y=\"60\">Target (dashed)</text>"
        << "<text x=\"610\" y=\"60\" fill=\"#b6382f\">Control input</text>\n";
    for (int tick = 0; tick <= 4; ++tick) {
        const double value = low + (high - low) * tick / 4.0;
        svg << "<path stroke=\"#dce3ed\" d=\"M84 " << y(value) << " H804\"/>"
            << "<text x=\"74\" y=\"" << y(value) + 4 << "\" text-anchor=\"end\">"
            << std::setprecision(4) << value << "</text>\n";
        const double step = lastStep * tick / 4.0;
        svg << "<text x=\"" << x(step) << "\" y=\"454\" text-anchor=\"middle\">"
            << step * c.dt << "</text>\n";
    }
    for (int tick = 0; tick <= 3; ++tick) {
        svg << "<path stroke=\"#dce3ed\" d=\"M84 " << actuatorY(tick) << " H804\"/>"
            << "<text x=\"74\" y=\"" << actuatorY(tick) + 4 << "\" text-anchor=\"end\">"
            << tick << "</text>\n";
    }
    svg << "<text x=\"444\" y=\"477\" text-anchor=\"middle\">Simulation time</text>\n"
        << "<path stroke=\"#526174\" stroke-dasharray=\"7 5\" d=\"M84 "
        << y(c.reference) << " H804\"/>\n";
    const auto draw = [&](const char* color, double Sample::*member, const auto& scale) {
        svg << "<polyline fill=\"none\" stroke=\"" << color << "\" stroke-width=\"2.3\" points=\"";
        for (const auto& s : run.samples) {
            svg << x(static_cast<double>(s.step)) << ',' << scale(s.*member) << ' ';
        }
        svg << "\"/>\n";
        const auto& last = run.samples.back();
        svg << "<circle r=\"3\" fill=\"" << color << "\" cx=\"" << x(last.step)
            << "\" cy=\"" << scale(last.*member) << "\"/>\n";
    };
    draw("#16815c", &Sample::openLoop, y);
    draw("#1756ab", &Sample::output, y);
    draw("#b6382f", &Sample::control, actuatorY);
    svg << "</g></svg>\n";
    csv.close();
    svg.close();
    if (!csv || !svg) {
        throw std::runtime_error("Could not finish writing the reports");
    }

    const auto writePlot = [&](const char* suffix, const char* label, const char* color,
                               double minimum, double maximum, const auto& valueAt) {
        auto path = stem;
        path += suffix;
        std::ofstream plot(path);
        plot.imbue(std::locale::classic());
        const auto scale = [minimum, maximum](double value) {
            return 320 - 230 * (value - minimum) / (maximum - minimum);
        };
        plot << "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 860 396\">\n"
             << "<rect width=\"860\" height=\"396\" fill=\"white\"/>\n"
             << "<g font-family=\"sans-serif\" fill=\"#17233a\">\n"
             << "<text x=\"84\" y=\"34\" font-size=\"23\">" << label << "</text>\n"
             << "<text x=\"84\" y=\"62\">" << model.title() << " | target "
             << c.reference << "</text>\n";
        for (int tick = 0; tick <= 4; ++tick) {
            const double level = minimum + (maximum - minimum) * tick / 4.0;
            const double step = lastStep * tick / 4.0;
            plot << "<path stroke=\"#dce3ed\" d=\"M84 " << scale(level) << " H804\"/>\n"
                 << "<text x=\"74\" y=\"" << scale(level) + 4
                 << "\" text-anchor=\"end\">" << level << "</text>\n"
                 << "<text x=\"" << x(step) << "\" y=\"351\" text-anchor=\"middle\">"
                 << step * c.dt << "</text>\n";
        }
        plot << "<text x=\"444\" y=\"378\" text-anchor=\"middle\">Simulation time</text>\n"
             << "<polyline fill=\"none\" stroke=\"" << color << "\" stroke-width=\"2.3\" points=\"";
        for (const auto& sample : run.samples) {
            plot << x(sample.step) << ',' << scale(valueAt(sample)) << ' ';
        }
        const auto& last = run.samples.back();
        plot << "\"/>\n<circle r=\"3\" fill=\"" << color << "\" cx=\"" << x(last.step)
             << "\" cy=\"" << scale(valueAt(last)) << "\"/>\n</g></svg>\n";
        plot.close();
        if (!plot) {
            throw std::runtime_error("Could not write plot: " + path.string());
        }
    };
    writePlot("_pid.svg", "PID output", "#1756ab", low, high,
              [](const Sample& sample) { return sample.output; });
    writePlot("_target.svg", "Target", "#526174", low, high,
              [&](const Sample&) { return c.reference; });
    writePlot("_open_loop.svg", "Open-loop output (u=1)", "#16815c", low, high,
              [](const Sample& sample) { return sample.openLoop; });
    writePlot("_control.svg", "Control input", "#b6382f", 0.0, 3.0,
              [](const Sample& sample) { return sample.control; });

}
