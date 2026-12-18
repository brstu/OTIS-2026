/** @file Control.cpp
 *  @brief Связь регулятора с моделями и запись переходного процесса.
 */
#include "Control.h"
#include "Model1_9.h"
#include "Model2_1.h"
#include "Model3_3.h"
#include "StabilityAnalyzer.h"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <stdexcept>

namespace pid {
Controller::Controller(Gains gains) : gain(gains) {
    for (double value : {gain.kp, gain.ki, gain.kd}) {
        if (!std::isfinite(value) || value < 0.0) {
            throw std::invalid_argument("Недопустимый коэффициент ПИД");
        }
    }
}

double Controller::update(double error) {
    const double delta = gain.kp * (error - previous)
                       + gain.ki * period * error
                       + gain.kd / period * (error - 2 * previous + older);
    if (!std::isfinite(delta)) {
        throw std::overflow_error("Ошибка вычисления приращения ПИД");
    }
    // В историю попадает только сигнал, который действительно подан на объект.
    control = std::clamp(control + delta, 0.0, 2.0);
    older = previous;
    previous = error;
    return control;
}

const char* label(Plant plant) {
    switch (plant) {
        case Plant::linear: return "1.9";
        case Plant::nonlinear: return "2.1";
        case Plant::differential: return "3.3";
    }
    throw std::invalid_argument("Нет такой модели");
}

Gains preset(Plant plant) {
    switch (plant) {
        case Plant::linear: return {0.8, 1.6, 0.005};
        case Plant::nonlinear: return {1.0, 4.0, 0.02};
        case Plant::differential: return {2.0, 1.1, 0.02};
    }
    throw std::invalid_argument("Нет такой модели");
}

std::unique_ptr<Model> makePlant(Plant plant) {
    switch (plant) {
        case Plant::linear: {
            constexpr double a1 = 0.4;
            constexpr double a2 = 0.3;
            constexpr double a3 = 0.1;
            if (!isStable(a1, a2, a3)) {
                throw std::domain_error("Исходная линейная модель неустойчива");
            }
            return std::make_unique<Model1_9>(a1, a2, a3, 0.5);
        }
        case Plant::nonlinear:
            return std::make_unique<Model2_1>(0.5, 0.1, 0.4, 0.2);
        case Plant::differential:
            return std::make_unique<Model3_3>(0.5, 0.8, period);
    }
    throw std::invalid_argument("Нет такой модели");
}

Result simulate(const Experiment& experiment) {
    const auto& [plant, gains, target, steps, epsilon] = experiment;
    if (!(target > 0 && target <= scale) || steps < 1 || steps > maxSteps ||
        (epsilon.has_value() && !(*epsilon > 0 && *epsilon < target))) {
        throw std::invalid_argument("Проверьте уставку, число шагов и допуск");
    }

    auto model = makePlant(plant);
    Controller controller(gains);
    Result result;
    double temperature = scale * model->retrieveState();
    result.samples.push_back({0, temperature, 0.0});
    int consecutive = 0;
    for (int k = 1; k <= steps; ++k) {
        const double command = controller.update((target - temperature) / scale);
        temperature = scale * model->step(command);
        if (!std::isfinite(temperature)) {
            throw std::overflow_error("Температура вышла за числовой диапазон");
        }
        result.samples.push_back({k, temperature, command});
        if (epsilon.has_value()) {
            consecutive = std::abs(target - temperature) <= *epsilon ? consecutive + 1 : 0;
            if (consecutive == hold) {
                result.settled = true;
                break;
            }
        }
    }
    return result;
}

void writeCsv(std::ostream& out, const Experiment& experiment, const Result& result) {
    const auto& g = experiment.gains;
    out << "step,time_s,model,target_C,y_C,error_C,u,kp,ki,kd,epsilon_C\n"
        << std::setprecision(12);
    for (const auto& row : result.samples) {
        out << row.k << ',' << row.k * period << ',' << label(experiment.plant) << ','
            << experiment.target << ',' << row.temperature << ','
            << experiment.target - row.temperature << ',' << row.command << ','
            << g.kp << ',' << g.ki << ',' << g.kd << ','
            << experiment.epsilon.value_or(0.0) << '\n';
    }
}

void writeTable(std::ostream& out, const Experiment& experiment, const Result& result) {
    constexpr auto rule = "+--------+-----------+------------+--------------+-------------+-------------+\n";
    const auto flags = out.flags();
    const auto precision = out.precision();
    out << std::fixed << std::right;
    for (const auto& row : result.samples) {
        if (row.k % 20 == 0) {
            out << rule << "|    Шаг |  Время, с |   Цель, °C |    Темп., °C |  Ошибка, °C |  Управление |\n" << rule;
        }
        out << "| " << std::setw(6) << row.k
            << " | " << std::setw(9) << std::setprecision(1) << row.k * period
            << " | " << std::setw(10) << std::setprecision(4) << experiment.target
            << " | " << std::setw(12) << row.temperature
            << " | " << std::setw(11) << experiment.target - row.temperature
            << " | " << std::setw(11) << std::setprecision(5) << row.command << " |\n";
    }
    out << rule;
    out.flags(flags);
    out.precision(precision);
}
} // namespace pid
