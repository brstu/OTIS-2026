#include <cmath>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>

#include "models.hpp"
#include "pid_controller.hpp"
#include "simulation.hpp"

namespace {
void require(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

void testLinearInitialStateAndReset() {
    LinearModel19 model(0.3, 0.2, 0.1, 0.5, 2.0, 1.0, -1.0);
    const double first = model.step(4.0);
    require(std::abs(first - 2.7) < 1e-12,
            "Линейная модель должна учитывать начальные y(0), y(-1), y(-2)");
    model.reset();
    require(std::abs(model.output() - 2.0) < 1e-12,
            "Сброс должен восстановить начальное значение y(0)");
    require(std::abs(model.step(4.0) - first) < 1e-12,
            "После сброса история линейной модели должна восстановиться");
}

void testOtherModelEquations() {
    NonlinearModel29 nonlinear(0.5, 2.0, 4.0);
    require(std::abs(nonlinear.step(-9.0) - (-4.0)) < 1e-12,
            "Нелинейная модель должна сохранять знак входного сигнала");

    DiffEqModel39 differential(2.0, 0.25, 1.0);
    const double expected = 1.0 + 0.5 * std::tanh(1.0);
    require(std::abs(differential.step(1.0) - expected) < 1e-12,
            "Дифференциальная модель должна использовать шаг Эйлера");
}

void testPidLimitsAndReset() {
    PidController controller(10.0, 2.0, 0.0, 1.0, -3.0, 3.0);
    require(controller.compute(10.0, 0.0) == 3.0,
            "Управление должно ограничиваться сверху");
    require(controller.compute(-10.0, 0.0) == -3.0,
            "Управление должно ограничиваться снизу");
    controller.reset();
    require(controller.compute(1.0, 0.0) == 3.0,
            "Сброс регулятора должен очистить его внутреннее состояние");
}

void testLinearClosedLoopConverges() {
    LinearModel19 model(0.3, 0.2, 0.1, 0.5, 0.0, 0.0, 0.0);
    PidController controller(0.5, 0.2, 0.1, 1.0, -100.0, 100.0);
    Simulation simulation(model, controller);
    const SimulationResult result = simulation.runUntilConverged(
        10.0, 0.05, 1000);

    require(result.converged, "Замкнутая линейная система должна сойтись");
    require(!result.rows.empty(), "Результат должен содержать шаги симуляции");
    require(std::abs(result.rows.back().error) <= 0.05,
            "Финальная ошибка должна быть не больше допуска");
}

void testFixedStepModeAndInputValidation() {
    DiffEqModel39 model(1.0, 0.1, 0.0);
    PidController controller(1.0, 0.1, 0.0, 0.1, -10.0, 10.0);
    Simulation simulation(model, controller);
    const SimulationResult result = simulation.runFixedSteps(1.0, 12);
    require(result.rows.size() == 12,
            "Фиксированный режим должен выполнить заданное число шагов");

    bool rejectedInvalidStep = false;
    try {
        simulation.runFixedSteps(1.0, 0);
    } catch (const std::invalid_argument&) {
        rejectedInvalidStep = true;
    }
    require(rejectedInvalidStep, "Нулевое число шагов должно быть отклонено");
}
}

int main() {
    try {
        testLinearInitialStateAndReset();
        testOtherModelEquations();
        testPidLimitsAndReset();
        testLinearClosedLoopConverges();
        testFixedStepModeAndInputValidation();
        std::cout << "Все 5 тестов пройдены.\n";
    } catch (const std::exception& error) {
        std::cerr << "Тест завершился ошибкой: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
