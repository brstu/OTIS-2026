#include "plot.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shellapi.h>
#else
#include <spawn.h>
#include <sys/types.h>
extern char** environ;
#endif

#include "path_utils.hpp"

namespace pidlab {

namespace {

std::string fmt(double v) {
    if (std::fabs(v) < 1e-12) v = 0.0;
    std::ostringstream out;
    out << std::setprecision(6) << v;
    return out.str();
}

double niceMultiplier(double norm) {
    if (norm < 1.5) return 1.0;
    if (norm < 3.5) return 2.0;
    if (norm < 7.5) return 5.0;
    return 10.0;
}

/// «Красивые» значения делений оси на отрезке [lo, hi].
std::vector<double> niceTicks(double lo, double hi, int target = 6) {
    std::vector<double> t;
    const double range = hi - lo;
    if (!(range > 0)) { t.push_back(lo); return t; }
    const double raw = range / target;
    const double mag = std::pow(10.0, std::floor(std::log10(raw)));
    const double step = niceMultiplier(raw / mag) * mag;
    for (double v = std::ceil(lo / step) * step; v <= hi + 1e-9 * step; v += step) t.push_back(v);
    return t;
}

void expand(double& lo, double& hi) {
    if (!(hi > lo)) { lo -= 1.0; hi += 1.0; return; }
    const double pad = 0.06 * (hi - lo);
    lo -= pad;
    hi += pad;
}

}  // namespace

std::string renderSvg(const SimResult& result, const std::string& title) {
    std::ostringstream s;
    const double W = 960.0;
    const double H = 560.0;
    s << "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 " << W << " " << H
      << "' width='100%' font-family='Segoe UI, Arial, sans-serif'>\n";
    s << "<rect width='" << W << "' height='" << H << "' fill='white'/>\n";
    s << "<text x='" << W / 2 << "' y='26' text-anchor='middle' font-size='17' font-weight='600'>"
      << title << "</text>\n";
    if (result.rows.empty()) {
        s << "<text x='50' y='80'>No data</text></svg>\n";
        return s.str();
    }

    double tmin = result.rows.front().t;
    double tmax = result.rows.back().t;
    if (!(tmax > tmin)) tmax = tmin + 1.0;
    double ymin = 1e300;
    double ymax = -1e300;
    double umin = 1e300;
    double umax = -1e300;
    for (const auto& r : result.rows) {
        ymin = std::min({ymin, r.y, r.w});
        ymax = std::max({ymax, r.y, r.w});
        umin = std::min(umin, r.u);
        umax = std::max(umax, r.u);
    }
    expand(ymin, ymax);
    expand(umin, umax);

    const double x0 = 70.0;
    const double y0 = 70.0;
    const double w = 820.0;
    const double h = 410.0;
    auto px = [x0, tmin, tmax, w](double t) { return x0 + (t - tmin) / (tmax - tmin) * w; };
    auto pyL = [y0, h, ymin, ymax](double v) { return y0 + h - (v - ymin) / (ymax - ymin) * h; };
    auto pyR = [y0, h, umin, umax](double v) { return y0 + h - (v - umin) / (umax - umin) * h; };

    // сетка и подписи левой оси (температура)
    for (double v : niceTicks(ymin, ymax)) {
        s << "<line x1='" << x0 << "' x2='" << x0 + w << "' y1='" << pyL(v) << "' y2='" << pyL(v)
          << "' stroke='#e3e3e3'/>\n";
        s << "<text x='" << x0 - 8 << "' y='" << pyL(v) + 4
          << "' text-anchor='end' font-size='12' fill='#1f77b4'>" << fmt(v) << "</text>\n";
    }
    // подписи правой оси (управление)
    for (double v : niceTicks(umin, umax)) {
        s << "<line x1='" << x0 + w << "' x2='" << x0 + w + 5 << "' y1='" << pyR(v) << "' y2='" << pyR(v)
          << "' stroke='#2ca02c'/>\n";
        s << "<text x='" << x0 + w + 9 << "' y='" << pyR(v) + 4
          << "' text-anchor='start' font-size='12' fill='#2ca02c'>" << fmt(v) << "</text>\n";
    }
    // ось времени
    for (double v : niceTicks(tmin, tmax, 8)) {
        s << "<line y1='" << y0 << "' y2='" << y0 + h << "' x1='" << px(v) << "' x2='" << px(v)
          << "' stroke='#f0f0f0'/>\n";
        s << "<text x='" << px(v) << "' y='" << y0 + h + 18
          << "' text-anchor='middle' font-size='12' fill='#444'>" << fmt(v) << "</text>\n";
    }
    s << "<rect x='" << x0 << "' y='" << y0 << "' width='" << w << "' height='" << h
      << "' fill='none' stroke='#888'/>\n";
    s << "<text x='" << x0 + w / 2 << "' y='" << y0 + h + 42
      << "' text-anchor='middle' font-size='13'>t, с</text>\n";
    s << "<text transform='translate(16," << y0 + h / 2
      << ") rotate(-90)' text-anchor='middle' font-size='13' fill='#1f77b4'>y(t), w — температура, °C</text>\n";
    s << "<text transform='translate(" << W - 14 << "," << y0 + h / 2
      << ") rotate(90)' text-anchor='middle' font-size='13' fill='#2ca02c'>u(t) — управление</text>\n";

    auto line = [&s, &result, &px](auto&& yfn, double SimRow::*f, const char* color, const char* extra) {
        s << "<polyline fill='none' stroke='" << color << "' stroke-width='2.2' " << extra << " points='";
        for (const auto& r : result.rows) s << px(r.t) << "," << yfn(r.*f) << " ";
        s << "'/>\n";
    };
    line(pyL, &SimRow::w, "#d62728", "stroke-dasharray='7 5'");
    line(pyR, &SimRow::u, "#2ca02c", "");
    line(pyL, &SimRow::y, "#1f77b4", "");

    // легенда
    s << "<line x1='90' x2='120' y1='52' y2='52' stroke='#1f77b4' stroke-width='2.5'/>"
         "<text x='126' y='56' font-size='13'>y(t) — выход объекта</text>\n"
         "<line x1='330' x2='360' y1='52' y2='52' stroke='#d62728' stroke-width='2.5' stroke-dasharray='7 5'/>"
         "<text x='366' y='56' font-size='13'>w — уставка</text>\n"
         "<line x1='520' x2='550' y1='52' y2='52' stroke='#2ca02c' stroke-width='2.5'/>"
         "<text x='556' y='56' font-size='13'>u(t) — управление (правая ось)</text>\n";
    s << "</svg>\n";
    return s.str();
}

bool writePlotHtml(const SimResult& result, const std::string& title, const std::string& path) {
    const auto safePath = resolveSafeOutputPath(path);
    if (!safePath) return false;

    std::ofstream f(*safePath);
    if (!f) return false;
    f << "<!DOCTYPE html>\n<html lang='ru'><head><meta charset='utf-8'><title>" << title
      << "</title></head>\n<body style='margin:0;background:#fafafa'>\n"
      << "<div style='max-width:1000px;margin:0 auto'>\n"
      << renderSvg(result, title) << "</div>\n</body></html>\n";
    return static_cast<bool>(f);
}

bool openInBrowser(const std::string& path) {
    const auto safePath = resolveSafeOutputPath(path);
    if (!safePath) return false;

    std::error_code ec;
    if (!std::filesystem::is_regular_file(*safePath, ec)) return false;

    const std::string target = safePath->string();
#ifdef _WIN32
    const HINSTANCE res = ShellExecuteA(nullptr, "open", target.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    return reinterpret_cast<intptr_t>(res) > 32;
#elif defined(__APPLE__)
    pid_t pid = 0;
    char* const argv[] = {const_cast<char*>("open"), const_cast<char*>(target.c_str()), nullptr};
    return posix_spawnp(&pid, "open", nullptr, nullptr, argv, environ) == 0;
#else
    pid_t pid = 0;
    char* const argv[] = {const_cast<char*>("xdg-open"), const_cast<char*>(target.c_str()), nullptr};
    return posix_spawnp(&pid, "xdg-open", nullptr, nullptr, argv, environ) == 0;
#endif
}

}  // namespace pidlab
