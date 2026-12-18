#pragma once

#include <cstddef>
#include <initializer_list>
#include <vector>

/// Одна строка таблицы результатов моделирования.
struct Sample {
    int tau;    ///< Номер шага (дискретное время)
    double u;   ///< Входное воздействие в момент tau
    double y;   ///< Выход модели в момент tau
};

/**
 * @brief Таблица переходного процесса: строки Sample и сводные показатели.
 *
 * Таблица является самостоятельным объектом: её создаёт Simulator,
 * печатает TablePrinter и сохраняет TableFileWriter.
 */
class SimulationTable {
public:
    SimulationTable() = default;
    explicit SimulationTable(std::vector<Sample> samples);
    SimulationTable(std::initializer_list<Sample> samples);

    bool empty() const noexcept;
    std::size_t size() const noexcept;
    const Sample& at(std::size_t index) const;
    const Sample& operator[](std::size_t index) const noexcept;
    const std::vector<Sample>& samples() const noexcept;
    void add(const Sample& sample);

    /// Минимальное значение выхода y (таблица не должна быть пустой).
    double minOutput() const;

    /// Максимальное значение выхода y (таблица не должна быть пустой).
    double maxOutput() const;

    /// Последнее значение выхода y (таблица не должна быть пустой).
    double finalOutput() const;

private:
    std::vector<Sample> samples_;
};
