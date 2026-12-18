#include "simulation.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <stdexcept>

double inputAt(InputType type, std::size_t step, double amplitude) {
    switch (type) {
    case InputType::Step: return amplitude;
    case InputType::Impulse: return step == 0 ? amplitude : 0.0;
    case InputType::Harmonic: return amplitude * std::sin(static_cast<double>(step));
    }
    throw std::invalid_argument("Unknown input signal");
}

std::string inputName(InputType type) {
    switch (type) {
    case InputType::Step: return "step";
    case InputType::Impulse: return "impulse";
    case InputType::Harmonic: return "harmonic";
    }
    throw std::invalid_argument("Unknown input signal");
}

std::vector<Row> simulate(const Model& model, InputType signal, std::size_t n,
                          double dt, double y0, double amplitude) {
    if (n == 0 || !std::isfinite(dt) || dt <= 0.0 ||
        !std::isfinite(y0) || !std::isfinite(amplitude)) {
        throw std::invalid_argument("Invalid simulation parameters");
    }
    std::vector<Row> rows;
    std::vector<double> inputs;
    rows.reserve(n);
    inputs.reserve(n);
    for (std::size_t step = 0; step < n; ++step) {
        const double u = inputAt(signal, step, amplitude);
        inputs.push_back(u);
        const double y = step == 0 ? y0 : rows.back().yNext;
        const double previousY = step == 0 ? 0.0 : rows.back().yCurrent;
        const double next = model.nextStep({step, y, previousY, u, inputs, dt});
        if (!std::isfinite(next)) {
            throw std::overflow_error(model.id() + " diverged at step " + std::to_string(step));
        }
        rows.push_back({step, u, y, next});
    }
    return rows;
}

void writeCsv(const std::filesystem::path& path, const std::vector<Row>& rows) {
    std::ofstream out(path);
    out.exceptions(std::ios::badbit | std::ios::failbit);
    out << "tau,u_tau,y_tau,y_tau_plus_1\n" << std::setprecision(12);
    for (const auto& [step, input, current, next] : rows) {
        out << step << ',' << input << ',' << current << ',' << next << '\n';
    }
    out.close();
}

void writeSvg(const std::filesystem::path& path, const Model& model,
              const std::vector<Row>& rows, const std::string& signalName,
              const std::string& color) {
    if (rows.empty()) {
        throw std::invalid_argument("Cannot graph an empty response");
    }
    const auto [low, high] = std::minmax_element(rows.begin(), rows.end(),
        [](const Row& a, const Row& b) { return a.yNext < b.yNext; });
    const double padding = std::max(0.15, (high->yNext - low->yNext) * 0.12);
    const double bottom = low->yNext - padding;
    const double span = high->yNext + padding - bottom;
    const auto lastStep = static_cast<double>(std::max(rows.size() - 1, std::size_t{1}));
    const auto x = [lastStep](double step) { return 85.0 + 762.0 * step / lastStep; };
    const auto y = [bottom, span](double value) { return 397.0 - 306.0 * (value - bottom) / span; };

    std::ofstream out(path);
    out.exceptions(std::ios::badbit | std::ios::failbit);
    out << R"svg(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 900 470">
<rect width="900" height="470" fill="white"/>
<g fill="#172135" font-family="sans-serif">
<text x="85" y="34" font-size="23">)svg" << model.title()
        << R"svg(</text><text x="85" y="62">)svg" << signalName << "</text>\n";
    for (int tick = 0; tick <= 4; ++tick) {
        const double value = bottom + span * tick / 4.0;
        const double step = lastStep * tick / 4.0;
        out << R"svg(<path stroke="#dce3ed" d="M85 )svg" << y(value) << R"svg( H847"/>
<text x="78" text-anchor="end" y=")svg" << y(value) + 5 << "\">"
            << std::setprecision(4) << value << "</text>\n"
            << R"svg(<text y="423" text-anchor="middle" x=")svg" << x(step) << "\">"
            << step + 1 << "</text>\n";
    }
    out << R"svg(<text x="466" y="453" text-anchor="middle">Step</text>
<polyline fill="none" stroke-width="2.5" stroke=")svg" << color << R"svg(" points=")svg";
    for (const auto& row : rows) {
        out << x(static_cast<double>(row.tau)) << ',' << y(row.yNext) << ' ';
    }
    out << "\"/>\n" << R"svg(<circle r="3" cx=")svg"
        << x(static_cast<double>(rows.back().tau)) << R"svg(" cy=")svg" << y(rows.back().yNext)
        << R"svg(" fill=")svg" << color << R"svg("/></g></svg>)svg";
    out.close();
}
