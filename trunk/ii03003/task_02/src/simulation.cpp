#include "simulation.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>

// Название входного сигнала
std::string inputName(InputType type) {
    switch (type) {
        case InputType::Step:
            return "step";

        case InputType::Impulse:
            return "impulse";

        case InputType::Harmonic:
            return "harmonic";
    }

    throw std::invalid_argument("Unknown input type");
}

// Значение входного сигнала
double inputAt(
    InputType type,
    std::size_t step,
    double amplitude
) {
    switch (type) {
        case InputType::Step:
            return amplitude;

        case InputType::Impulse:
            return step == 0 ? amplitude : 0.0;

        case InputType::Harmonic:
            return amplitude * std::sin(
                static_cast<double>(step)
            );
    }

    throw std::invalid_argument("Unknown input type");
}

// ============================================
// Основная симуляция
// ============================================

std::vector<Row> simulate(
    const Model& model,
    InputType signal,
    std::size_t n,
    double dt,
    double y0,
    double amplitude
) {
    if (n == 0 || !(dt > 0.0) ||
        !std::isfinite(dt) ||
        !std::isfinite(y0) ||
        !std::isfinite(amplitude)) {

        throw std::invalid_argument(
            "Invalid simulation parameters"
        );
    }

    std::vector<double> inputs;
    inputs.reserve(n);

    std::vector<Row> rows;
    rows.reserve(n);

    double y = y0;
    double previousY = 0.0;

    for (std::size_t tau = 0; tau < n; ++tau) {

        // Формирование входного сигнала
        const double u = inputAt(
            signal, tau, amplitude
        );

        // Сохранение истории входов
        inputs.push_back(u);

        // Вычисление следующего состояния
        const double next = model.nextStep({
            tau,
            y,
            previousY,
            u,
            inputs,
            dt
        });

        // Проверка корректности результата
        if (!std::isfinite(next)) {
            throw std::runtime_error(
                model.id() +
                " diverged at step " +
                std::to_string(tau) +
                "; change coefficients or dt"
            );
        }

        // Добавление результата
        rows.push_back({
            tau,
            u,
            y,
            next
        });

        // Обновление состояния
        previousY = y;
        y = next;
    }

    return rows;
}

// ============================================
// Запись CSV
// ============================================

void writeCsv(
    const std::filesystem::path& path,
    const std::vector<Row>& rows
) {
    std::ofstream out(path);

    if (!out) {
        throw std::ios_base::failure(
            "Cannot open CSV: " + path.string()
        );
    }

    out << "tau,u_tau,y_tau,y_tau_plus_1\n";
    out << std::setprecision(12);

    for (const Row& r : rows) {
        out << r.tau << ','
            << r.input << ','
            << r.yCurrent << ','
            << r.yNext << '\n';
    }

    if (!out) {
        throw std::ios_base::failure(
            "Error writing CSV: " + path.string()
        );
    }
}

// ============================================
// Вспомогательные функции SVG
// ============================================

namespace {

// Преобразование числа в строку
std::string number(
    double value,
    int precision = 3
) {
    std::ostringstream ss;

    ss << std::fixed
       << std::setprecision(precision)
       << value;

    return ss.str();
}

// Преобразование результатов в координаты SVG
std::string polyline(
    const std::vector<Row>& rows,
    double left,
    double top,
    double plotWidth,
    double plotHeight,
    double low,
    double high
) {
    std::ostringstream ss;

    ss << std::fixed << std::setprecision(2);

    for (std::size_t i = 0; i < rows.size(); ++i) {

        // Координата X
        const double x =
            left + (
                rows.size() == 1
                    ? 0.0
                    : plotWidth *
                      static_cast<double>(i) /
                      static_cast<double>(rows.size() - 1)
            );

        // Координата Y
        const double y =
            top +
            (high - rows[i].yNext) /
            (high - low) * plotHeight;

        if (i != 0) {
            ss << ' ';
        }

        ss << x << ',' << y;
    }

    return ss.str();
}

} // namespace

// ============================================
// Создание SVG для ОДНОГО сигнала
// ============================================

void writeSvg(
    const std::filesystem::path& path,
    const Model& model,
    const std::vector<Row>& rows,
    const std::string& signalName,
    const std::string& color
) {
    if (rows.empty()) {
        throw std::invalid_argument(
            "SVG requires nonempty data"
        );
    }

    // Поиск минимального и максимального значения
    double minY = 0.0;
    double maxY = 0.0;

    for (const Row& r : rows) {
        minY = std::min(minY, r.yNext);
        maxY = std::max(maxY, r.yNext);
    }

    // Отступы по вертикали
    const double padding =
        std::max(0.15, (maxY - minY) * 0.12);

    minY -= padding;
    maxY += padding;

    // Размеры графика
    constexpr double L = 88;
    constexpr double T = 113;
    constexpr double W = 960;
    constexpr double H = 420;

    std::ofstream out(path);

    if (!out) {
        throw std::ios_base::failure(
            "Cannot open SVG: " + path.string()
        );
    }

    // Начало SVG
    out << R"svg(<svg xmlns="http://www.w3.org/2000/svg" )svg"
           R"svg(width="1130" height="650" )svg"
           R"svg(viewBox="0 0 1130 650">
)svg";

    // Белый фон
    out << R"svg(<rect width="1130" height="650" )svg"
           R"svg(fill="#ffffff"/>
)svg";

    // Название модели
    out << R"svg(<text x="88" y="48" )svg"
           R"svg(font-family="Arial" )svg"
           R"svg(font-size="25" )svg"
           R"svg(font-weight="bold" )svg"
           R"svg(fill="#172135">)svg"
        << model.title()
        << "</text>\n";

    // Название входного сигнала
    out << R"svg(<text x="88" y="80" )svg"
           R"svg(font-family="Arial" )svg"
           R"svg(font-size="18" )svg"
           R"svg(fill="#51627a">)svg"
        << signalName
        << "</text>\n";

    // Область построения
    out << R"svg(<rect x=")svg" << L
        << R"svg(" y=")svg" << T
        << R"svg(" width=")svg" << W
        << R"svg(" height=")svg" << H
        << R"svg(" fill="#f8fafc"/>
)svg";

    // Горизонтальные линии сетки
    for (int i = 0; i <= 5; ++i) {

        const double y = T + H * i / 5.0;

        const double value =
            maxY - (maxY - minY) * i / 5.0;

        out << R"svg(<line x1=")svg" << L
            << R"svg(" x2=")svg" << (L + W)
            << R"svg(" y1=")svg" << y
            << R"svg(" y2=")svg" << y
            << R"svg(" stroke="#d8e0ea"/>
)svg";

        // Числовая подпись Y
        out << R"svg(<text x=")svg" << (L - 13)
            << R"svg(" y=")svg" << (y + 5)
            << R"svg(" text-anchor="end" )svg"
               R"svg(font-family="Arial" )svg"
               R"svg(font-size="13" )svg"
               R"svg(fill="#51627a">)svg"
            << number(value)
            << "</text>\n";
    }

    // Вертикальные линии сетки
    for (int i = 0; i <= 5; ++i) {

        const double x = L + W * i / 5.0;

        const auto step =
            1 + static_cast<std::size_t>(
                std::llround(
                    static_cast<double>(rows.size() - 1) * i / 5.0
                )
            );

        out << R"svg(<line x1=")svg" << x
            << R"svg(" x2=")svg" << x
            << R"svg(" y1=")svg" << T
            << R"svg(" y2=")svg" << (T + H)
            << R"svg(" stroke="#e7edf4"/>
)svg";

        // Подпись шага
        out << R"svg(<text x=")svg" << x
            << R"svg(" y=")svg" << (T + H + 26)
            << R"svg(" text-anchor="middle" )svg"
               R"svg(font-family="Arial" )svg"
               R"svg(font-size="13" )svg"
               R"svg(fill="#51627a">)svg"
            << step
            << "</text>\n";
    }

    // Основная линия графика
    out << R"svg(<polyline points=")svg"
        << polyline(
            rows,
            L,
            T,
            W,
            H,
            minY,
            maxY
        )
        << R"svg(" fill="none" )svg"
           R"svg(stroke=")svg" << color
        << R"svg(" stroke-width="3" )svg"
           R"svg(stroke-linecap="round" )svg"
           R"svg(stroke-linejoin="round"/>
)svg";

    // Если всего одна точка
    if (rows.size() == 1) {

        const double pointY =
            T + (maxY - rows[0].yNext) /
                (maxY - minY) * H;

        out << R"svg(<circle cx=")svg" << L
            << R"svg(" cy=")svg" << pointY
            << R"svg(" r="4" )svg"
               R"svg(fill=")svg" << color
            << R"svg("/>
)svg";
    }

    // Подпись оси X
    out << R"svg(<text x="568" y="580" )svg"
           R"svg(font-family="Arial" )svg"
           R"svg(font-size="15" )svg"
           R"svg(text-anchor="middle" )svg"
           R"svg(fill="#334155">)svg"
           "tau+1</text>\n";

    // Подпись оси Y
    // a.u. = условные единицы
    out << R"svg(<text x="27" y="326" )svg"
           R"svg(font-family="Arial" )svg"
           R"svg(font-size="15" )svg"
           R"svg(text-anchor="middle" )svg"
           R"svg(fill="#334155" )svg"
           R"svg(transform="rotate(-90 27 326)">)svg"
           "y (a.u.)</text>\n";

    // Завершение SVG
    out << "</svg>\n";

    if (!out) {
        throw std::ios_base::failure(
            "Error writing SVG: " + path.string()
        );
    }
}
