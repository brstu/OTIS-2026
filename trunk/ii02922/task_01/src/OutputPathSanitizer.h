#pragma once

#include <string>

/**
 * @brief Очистка пути к файлу результатов.
 *
 * Разрешены только латинские буквы, цифры, точка, дефис, подчёркивание,
 * разделители каталогов и двоеточие; переходы вида ".." запрещены.
 */
class OutputPathSanitizer {
public:
    static std::string sanitize(const std::string& raw);
};
