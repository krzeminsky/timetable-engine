#pragma once

#include <filesystem>
#include <fstream>
#include <iostream>
#include <span>
#include <timetable_engine/output_generated.h>
#include <timetable_engine/refactored/model.hpp>
#include <vector>

namespace tt {

inline constexpr std::string_view TARGET_FILE_EXT = ".ttinput";
inline constexpr std::string_view OUTPUT_FILE_EXT = ".ttoutput";

namespace fs = std::filesystem;

bool writeToStream(std::ostream &stream, uint8_t *buffer, std::size_t size);

std::vector<fs::path> getInputFiles(const fs::path &inputPath);

flatbuffers::DetachedBuffer getOutputBuffer(const tt::Model &model, std::span<const double> columns);

} // namespace tt