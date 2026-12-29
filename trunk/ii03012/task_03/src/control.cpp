/**
 * @mainpage ПИД-регулирование температуры
 *
 * Вариант 4, группа ИИ-30, Мацуй Н. В.
 *
 * Выберите объект функцией makePlant() и передайте его в simulate().
 * На каждом шаге Controller обновляет команду нагревателя в пределах от 0 до 10.
 * Коэффициенты задаёт структура Gains. Результат опыта хранится в Result.
 *
 * @section example Пример запуска
 * @code{.sh}
 * ii03012_task_03 3 B 2 200 0.02 1 0.8 0.05 result.csv
 * @endcode
 * Модель 3.8 впервые попадает в полосу 2 ± 0,02 °C на шаге 40 (4 с).
 * Режим B завершает опыт при первом попадании, режим A позволяет проследить
 * последующее поведение температуры до заданного числа шагов.
 * В CSV каждая строка соответствует одному измерению Sample, включая начальное.
 */
#include "control.h"
#include "DiffEquations.h"
#include "LinearModels.h"
#include "NonLinearModels.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

Controller::Controller(Gains gains, double dt, double limit)
    : gains_(gains), dt_(dt), limit_(limit) {
    if (!std::isfinite(dt) || dt <= 0 || !std::isfinite(limit) || limit <= 0 ||
        !std::isfinite(gains.kp) || !std::isfinite(gains.ki) || !std::isfinite(gains.kd))
        throw std::invalid_argument("Invalid PID parameters");
}

double Controller::update(double error) {
    const double delta = gains_.kp * (error - previous_) + gains_.ki * error * dt_
                       + gains_.kd * (error - 2 * previous_ + older_) / dt_;
    if (!std::isfinite(delta))
        throw std::overflow_error("Non-finite PID increment");
    output_ = std::clamp(output_ + delta, 0.0, limit_);
    older_ = previous_;
    previous_ = error;
    return output_;
}

std::unique_ptr<Model> makePlant(int index, double dt) {
    if (!std::isfinite(dt) || dt <= 0)
        throw std::invalid_argument("Invalid sampling period");
    switch (index) {
        case 1: return std::make_unique<Model1_4>(0.8, 1.0);
        case 2: return std::make_unique<Model2_6>(0.1, 0.3, 0.5);
        case 3: return std::make_unique<Model3_8>(0.5, 0.1, 1.0, dt);
        default: throw std::invalid_argument("Choose plant 1, 2 or 3");
    }
}

Result simulate(Model& plant, Gains gains, Mode mode, double target, int steps, double epsilon, double dt) {
    if (!std::isfinite(target) || !std::isfinite(epsilon) || epsilon <= 0 || steps < 1 || steps > 100000)
        throw std::invalid_argument("Invalid target, tolerance or step count");
    Controller controller(gains, dt, 10.0);
    plant.reset(0);
    Result result{{{0, 0, target, 0, target, 0}}, mode == Mode::Fixed ? Stop::Horizon : Stop::Limit};
    for (int k = 1; k <= steps; ++k) {
        if (mode == Mode::Tolerance && std::abs(result.samples.back().error) <= epsilon)
            break;
        const double applied = controller.update(result.samples.back().error);
        const double y = plant.step(applied);
        if (!std::isfinite(y) || std::abs(y) > 1e6) {
            result.stop = Stop::Diverged;
            return result;
        }
        result.samples.push_back({k, k * dt, target, y, target - y, applied});
    }
    if (mode == Mode::Tolerance && std::abs(result.samples.back().error) <= epsilon)
        result.stop = Stop::Reached;
    return result;
}
