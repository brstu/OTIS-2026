
#pragma once

#include "models.hpp"

#include <cstddef>
#include <filesystem>
#include <string>
#include <vector>

// Тип входного сигнала
enum class InputType {
    Step,
    Impulse,
    Harmonic
};

// Название сигнала
std::string inputName(InputType type);

// Значение сигнала с заданной амплитудой
double inputAt(
    InputType type,
    std::size_t step,
    double amplitude = 1.0
);

// Одна строка результатов
struct Row {
    std::size_t tau;
    double input;
    double yCurrent;
    double yNext;
};

// Моделирование
std::vector<Row> simulate(
    const Model& model,
    InputType signal,
    std::size_t n,
    double dt,
    double y0 = 0.0,
    double amplitude = 1.0
);

// Сохранение таблицы в CSV
void writeCsv(
    const std::filesystem::path& path,
    const std::vector<Row>& rows
);

// Создание одного SVG-графика
void writeSvg(
    const std::filesystem::path& path,
    const Model& model,
    const std::vector<Row>& rows,
    const std::string& signalName,
    const std::string& color
);
