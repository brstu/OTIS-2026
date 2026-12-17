#pragma once

#include <memory>
#include <string>
#include <vector>

#include "Model.h"

/// Идентификаторы моделей варианта № 11.
namespace model_ids {
inline constexpr const char* kModel11 = "1.1";
inline constexpr const char* kModel25 = "2.5";
inline constexpr const char* kModel39 = "3.9";
}  // namespace model_ids

/// Фабрика моделей: "1.1", "2.5", "3.9" (бросает invalid_argument).
std::unique_ptr<Model> makeModel(const std::string& id, double a, double b);

/// Список доступных идентификаторов моделей.
std::vector<std::string> availableModels();
