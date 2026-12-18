/** @file export.hpp @brief Tabular data and transition plot export. */
#pragma once
#include "pid.hpp"
#include <filesystem>

/// Write the samples to CSV and an SVG plot with response and actuator panels.
void exportRun(const std::filesystem::path& stem, const Model& model, const Config& config, const Run& run);

