#pragma once

#include <memory>
#include <string_view>

#include "Model.h"

/// Фабрика моделей объекта управления по идентификатору варианта.
class ModelFactory {
public:
    static std::unique_ptr<Model> create(std::string_view id,
                                         double a = 0.8,
                                         double b = 1.0);
};
