#include <iostream>
#include <timetable_engine/config.hpp>
#include <timetable_engine/logger.hpp>
#include <vector>

inline constexpr std::string_view TARGET_FILE_EXT = ".ttinput";

std::vector<fs::path> getInputFiles(const fs::path inputPath) {
	std::vector<fs::path> result;

	for (const auto &entry : fs::directory_iterator(inputPath))
		if (entry.is_regular_file() && entry.file_size() > 0 && entry.path().extension() == TARGET_FILE_EXT)
			result.push_back(entry.path());

	return result; // ? vector is moved, not copied
}

void runEngine(const Config &config) {
	auto inputFiles = getInputFiles(config.inputPath());

	if (inputFiles.size() == 0) {
		Logger::warn(std::format("Found 0 non-empty {} files to process. Exiting", TARGET_FILE_EXT));
		return;
	}

	fs::create_directories(config.outputPath());

	for (const auto &path : inputFiles) {
		try {
			// TODO: process file
		} catch (const std::exception &ex) {
			Logger::error(std::format("[{}] Failed to process file: {}", path.string(), ex.what()));
			continue;
		}
	}
}

int main(int argc, char *argv[]) {
	auto config = Config::create(argc, argv);
	if (!config.has_value()) {
		Logger::fail("Failed to parse command: " + config.error());
		return 1;
	}

	try {
		runEngine(config.value());
	} catch (const std::exception &ex) {
		Logger::fail("Critical error: " + std::string(ex.what()));

		return 1;
	}

	return 0;
}
