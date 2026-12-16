/**
 * @file path_utils.hpp
 * @brief Валидация пользовательских путей к файлам (защита от Path Traversal и инъекций).
 */
#pragma once

#include <filesystem>
#include <optional>
#include <string_view>

namespace pidlab {

/**
 * @brief Проверить и нормализовать путь выходного файла относительно текущего рабочего каталога.
 *
 * Отклоняет пустые пути, управляющие символы, спецсимволы оболочки и выход за пределы
 * текущего рабочего каталога (Path Traversal).
 *
 * @param rawPath исходный путь от пользователя
 * @return нормализованный путь внутри рабочего каталога или std::nullopt при нарушении
 */
std::optional<std::filesystem::path> resolveSafeOutputPath(std::string_view rawPath);

}  // namespace pidlab
