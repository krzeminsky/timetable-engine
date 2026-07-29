#include "highs.h"
#include <algorithm>
#include <iostream>
#include <mio/mmap.hpp>
#include <stdexcept>
#include <timetable_engine/config.hpp>
#include <timetable_engine/logger.hpp>
#include <timetable_engine/model.hpp>
#include <timetable_engine/payload_generated.h>
#include <vector>

inline constexpr std::string_view TARGET_FILE_EXT = ".ttinput";

void processFile(const std::filesystem::path filePath) {
	mio::mmap_source roMap(filePath);

	auto payload = GetPayload(roMap.data());

	Highs highs;
	highs.setOptionValue("output_flag", false);

	auto variables = model::VirtualModelVariablesMap(payload);

	model::buildModel(highs, payload, variables);

	auto status = highs.run();

	if (status == HighsStatus::kError) {
		throw std::runtime_error("Solver failed to start.");
	}

	auto modelStatus = highs.getModelStatus();

	if (modelStatus != HighsModelStatus::kOptimal) {
		Logger::warn(std::format(
			"Solver could not find the optimal solution. Status: {}.",
			highs.modelStatusToString(modelStatus)));

		return;
	}

	// TODO: dump solution to a file
}

std::vector<std::filesystem::path> getInputFiles(const std::filesystem::path inputPath) {
	std::vector<std::filesystem::path> result;

	for (const auto &entry : std::filesystem::directory_iterator(inputPath))
		if (entry.is_regular_file() && entry.file_size() > 0 && entry.path().extension() == TARGET_FILE_EXT)
			result.push_back(entry.path());

	return result; // ? vector is moved, not copied
}

void runEngine(const Config &config) {
	auto inputFiles = getInputFiles(config.inputPath());

	if (inputFiles.size() == 0) {
		Logger::warn(std::format("Found 0 non-empty {} files to process. Exiting.", TARGET_FILE_EXT));
		return;
	}

	std::filesystem::create_directories(config.outputPath());

	for (const auto &path : inputFiles) {
		try {
			processFile(path);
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
