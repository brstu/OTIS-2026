#pragma once

#include <stdexcept>

/// Ошибка симуляции: некорректный путь или невозможность сохранить таблицу.
class SimulationError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};
