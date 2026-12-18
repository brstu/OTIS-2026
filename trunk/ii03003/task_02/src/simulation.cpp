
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
        throw std::runtime_error(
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
        throw std::runtime_error(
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
        throw std::runtime_error(
            "Cannot open SVG: " + path.string()
        );
    }

    // Начало SVG
    out << "<svg xmlns=\"http://www.w3.org/2000/svg\" "
           "width=\"1130\" height=\"650\" "
           "viewBox=\"0 0 1130 650\">\n";

    // Белый фон
    out << "<rect width=\"1130\" height=\"650\" "
           "fill=\"#ffffff\"/>\n";

    // Название модели
    out << "<text x=\"88\" y=\"48\" "
           "font-family=\"Arial\" "
           "font-size=\"25\" "
           "font-weight=\"bold\" "
           "fill=\"#172135\">"
        << model.title()
        << "</text>\n";

    // Название входного сигнала
    out << "<text x=\"88\" y=\"80\" "
           "font-family=\"Arial\" "
           "font-size=\"18\" "
           "fill=\"#51627a\">"
        << signalName
        << "</text>\n";

    // Область построения
    out << "<rect x=\"" << L
        << "\" y=\"" << T
        << "\" width=\"" << W
        << "\" height=\"" << H
        << "\" fill=\"#f8fafc\"/>\n";

    // Горизонтальные линии сетки
    for (int i = 0; i <= 5; ++i) {

        const double y = T + H * i / 5.0;

        const double value =
            maxY - (maxY - minY) * i / 5.0;

        out << "<line x1=\"" << L
            << "\" x2=\"" << (L + W)
            << "\" y1=\"" << y
            << "\" y2=\"" << y
            << "\" stroke=\"#d8e0ea\"/>\n";

        // Числовая подпись Y
        out << "<text x=\"" << (L - 13)
            << "\" y=\"" << (y + 5)
            << "\" text-anchor=\"end\" "
               "font-family=\"Arial\" "
               "font-size=\"13\" "
               "fill=\"#51627a\">"
            << number(value)
            << "</text>\n";
    }

    // Вертикальные линии сетки
    for (int i = 0; i <= 5; ++i) {

        const double x = L + W * i / 5.0;

        const auto step =
            1 + static_cast<std::size_t>(
                std::llround(
                    (rows.size() - 1) * i / 5.0
                )
            );

        out << "<line x1=\"" << x
            << "\" x2=\"" << x
            << "\" y1=\"" << T
            << "\" y2=\"" << (T + H)
            << "\" stroke=\"#e7edf4\"/>\n";

        // Подпись шага
        out << "<text x=\"" << x
            << "\" y=\"" << (T + H + 26)
            << "\" text-anchor=\"middle\" "
               "font-family=\"Arial\" "
               "font-size=\"13\" "
               "fill=\"#51627a\">"
            << step
            << "</text>\n";
    }

    // Основная линия графика
    out << "<polyline points=\""
        << polyline(
            rows,
            L,
            T,
            W,
            H,
            minY,
            maxY
        )
        << "\" fill=\"none\" "
           "stroke=\"" << color
        << "\" stroke-width=\"3\" "
           "stroke-linecap=\"round\" "
           "stroke-linejoin=\"round\"/>\n";

    // Если всего одна точка
    if (rows.size() == 1) {

        const double pointY =
            T + (maxY - rows[0].yNext) /
                (maxY - minY) * H;

        out << "<circle cx=\"" << L
            << "\" cy=\"" << pointY
            << "\" r=\"4\" "
               "fill=\"" << color
            << "\"/>\n";
    }

    // Подпись оси X
    out << "<text x=\"568\" y=\"580\" "
           "font-family=\"Arial\" "
           "font-size=\"15\" "
           "text-anchor=\"middle\" "
           "fill=\"#334155\">"
           "tau+1</text>\n";

    // Подпись оси Y
    // a.u. = условные единицы
    out << "<text x=\"27\" y=\"326\" "
           "font-family=\"Arial\" "
           "font-size=\"15\" "
           "text-anchor=\"middle\" "
           "fill=\"#334155\" "
           "transform=\"rotate(-90 27 326)\">"
           "y (a.u.)</text>\n";

    // Завершение SVG
    out << "</svg>\n";

    if (!out) {
        throw std::runtime_error(
            "Error writing SVG: " + path.string()
        );
    }
}
