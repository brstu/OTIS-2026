/** @file Plant.h
 * @brief Три объекта управления варианта 13 с параметрами первой работы.
 */
#pragma once
#include <memory>

/// Модели и дискретный регулятор группы ИИ-29, вариант 13.
namespace pid14 {
/// Номер пункта меню соответствует одному из трёх объектов.
enum class Kind { linear = 1, relay = 2, decay = 3 };

/// Абстрактный объект. Каждый экземпляр хранит собственное состояние.
class Plant {
public:
    virtual ~Plant() = default;
    /// Текущее значение температуры до следующего шага.
    double value() const { return y; }
    /// Применяет сигнал u(k) и возвращает y(k+1).
    virtual double step(double u) = 0;
protected:
    /// Устанавливает начальную температуру.
    explicit Plant(double initial) : y(initial) {}
    /// Сохраняет рассчитанную температуру следующего шага.
    void setValue(double next) { y = next; }
private:
    double y; ///< Текущее значение выхода.
};

/// Модель 1.3 с двумя отсчётами температуры и y(-1) = y(0) = 0.
class Linear final : public Plant {
public:
    /// Начальное состояние покоя.
    Linear() : Plant(0) {}
    /// Вычисляет 0,6 y(k) − 0,15 y(k−1) + 0,4 u(k).
    double step(double u) override;
private:
    double previous = 0; ///< Предыдущая температура.
};

/// Модель 2.7 с реле и порогами ±0,2.
class Relay final : public Plant {
public:
    /// На нулевом выходе реле выбирает отрицательную ветвь внутри полосы.
    Relay() : Plant(0) {}
    /// Вычисляет 0,75 y(k) + 0,5 R(u,y).
    double step(double u) override;
};

/// Модель 3.1. Свободное затухание не зависит от управляющего воздействия.
class Decay final : public Plant {
public:
    /// Начальное значение равно 10.
    Decay() : Plant(10) {}
    /// Выполняет шаг Эйлера для dy/dt = −0,15 y.
    double step(double u) override;
};

/// Создаёт новый объект с начальными условиями первой работы.
std::unique_ptr<Plant> makePlant(Kind kind);
/// Возвращает период дискретизации объекта и регулятора.
double period(Kind kind);
/// Возвращает номер математической модели для заголовка графика.
const char* label(Kind kind);
}
