#include "OutputPathSanitizer.h"

#include "SimulationError.h"

std::string OutputPathSanitizer::sanitize(const std::string& raw) {
    static constexpr char kAllowed[] =
        "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789._-/\\:";
    std::string path;
    path.reserve(raw.size());
    for (const char c : raw) {
        for (const char ok : kAllowed) {
            if (c == ok) {
                path.push_back(ok);
                break;
            }
        }
    }
    if (path.empty() || path == "." || path == ".." ||
        path.find("..") != std::string::npos) {
        throw SimulationError(
            "Недопустимый путь к файлу: разрешены латиница, цифры, точка, "
            "дефис, подчёркивание, разделители каталогов и двоеточие");
    }
    return path;
}
