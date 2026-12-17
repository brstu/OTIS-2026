#include "path_utils.hpp"

#include <algorithm>
#include <system_error>

namespace pidlab {

namespace {

bool hasForbiddenChars(std::string_view s) {
    const std::string_view forbidden = "\"'`$&|;<>()!\n\r\t";
    return std::any_of(s.begin(), s.end(), [forbidden](unsigned char ch) {
        return ch < 0x20 || ch == 0x7f ||
               forbidden.find(static_cast<char>(ch)) != std::string_view::npos;
    });
}

bool isWithinBase(const std::filesystem::path& base, const std::filesystem::path& target) {
    auto bIt = base.begin();
    auto tIt = target.begin();
    for (; bIt != base.end() && tIt != target.end(); ++bIt, ++tIt) {
        if (*bIt != *tIt) return false;
    }
    return bIt == base.end();
}

}  // namespace

std::optional<std::filesystem::path> resolveSafeOutputPath(std::string_view rawPath) {
    if (rawPath.empty() || hasForbiddenChars(rawPath)) return std::nullopt;

    std::error_code ec;
    const std::filesystem::path baseDir = std::filesystem::weakly_canonical(
        std::filesystem::current_path(ec), ec);
    if (ec || baseDir.empty()) return std::nullopt;

    const std::filesystem::path inputPath(rawPath);
    const std::filesystem::path candidate = inputPath.is_absolute() ? inputPath : (baseDir / inputPath);
    const std::filesystem::path resolved = std::filesystem::weakly_canonical(candidate, ec);
    if (ec || resolved.empty()) return std::nullopt;

    if (resolved == baseDir || !isWithinBase(baseDir, resolved)) return std::nullopt;

    return resolved;
}

}  // namespace pidlab
