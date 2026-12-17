#pragma once

#include "control.hpp"

#include <iosfwd>
#include <string_view>

namespace otis3 {

/// Writes an SVG with the reference, closed-loop output, open-loop output and applied control.
void writePlot(std::ostream& out, std::string_view label, const Settings& settings,
               const Trace& trace, const std::vector<double>& openLoop);

} // namespace otis3
