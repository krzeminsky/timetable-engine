#include "highs.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <mio/mmap.hpp>
#include <stdexcept>
#include <timetable_engine/config.hpp>
#include <timetable_engine/logger.hpp>
#include <timetable_engine/model.hpp>
#include <timetable_engine/output_generated.h>
#include <timetable_engine/payload_generated.h>
#include <vector>

#include <timetable_engine/refactored/constraints.hpp>
#include <timetable_engine/refactored/filesystem.hpp>
#include <timetable_engine/refactored/model.hpp>

void processFile(const std::filesystem::path filePath, const std::filesystem::path outputPath) {
	mio::mmap_source roMap(filePath.string());

	const auto &payload = *GetPayload(roMap.data());
	tt::Model model(payload);

	Highs highs;
	highs.setOptionValue("output_flag", false);

	highs.passModel(model.buildModel());

	auto status = highs.run();
	if (status == HighsStatus::kError)
		throw std::runtime_error("Solver failed to start");

	auto modelStatus = highs.getModelStatus();
	if (modelStatus != HighsModelStatus::kOptimal) {
		Logger::warn(std::format(
			"Solver could not find the optimal solution. Status: {}",
			highs.modelStatusToString(modelStatus)));

		return;
	}

	const HighsSolution &solution = highs.getSolution();

	auto outputBuffer = tt::getOutputBuffer(model, solution.col_value);

	std::ofstream out(outputPath, std::ios::binary);
	tt::writeToStream(out, outputBuffer.data(), outputBuffer.size());
}

void runEngine(const Config &config) {
	auto inputFiles = tt::getInputFiles(config.inputPath());

	if (inputFiles.size() == 0) {
		Logger::warn(std::format("Found 0 non-empty {} files to process. Exiting.", tt::TARGET_FILE_EXT));
		return;
	}

	std::filesystem::create_directories(config.outputPath());

	for (const auto &path : inputFiles) {
		try {
			auto outputDist = config.outputPath() / path.filename();
			outputDist.replace_extension(tt::OUTPUT_FILE_EXT);

			processFile(path, outputDist);

			Logger::info(std::format("[{}] Successfully processed file.", path.string()));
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
