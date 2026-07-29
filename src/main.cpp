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

inline constexpr std::string_view TARGET_FILE_EXT = ".ttinput";
inline constexpr std::string_view OUTPUT_FILE_EXT = ".ttoutput";

void writeResult(
	const std::filesystem::path &outputPath,
	const std::vector<double> &columns,
	const Payload *payloadPtr,
	const std::size_t varCount) {

	flatbuffers::FlatBufferBuilder builder(64 + (varCount * sizeof(Assignment)));

	Assignment *rawAssignments = nullptr;
	auto result_offset = builder.CreateUninitializedVectorOfStructs<Assignment>(
		varCount,
		&rawAssignments);

	auto payloadGroups = payloadPtr->groups();

	size_t currentAssignmentIdx = 0;
	size_t currentColIdx = 0;
	for (const auto user : *payloadPtr->users()) {
		auto userId = user->id();

		for (const auto groupId : *user->group_ids()) {
			auto begIdx = currentColIdx;
			auto groupSlotIds = payloadGroups->LookupByKey(groupId)->slot_ids();

			for (const auto slotId : *groupSlotIds) {
				if (columns[currentColIdx] > 0.5) {
					rawAssignments[currentAssignmentIdx] = Assignment(userId, slotId);
					currentAssignmentIdx++;

					// * Due to single-slot-per-group constraint we don't need to check the rest of the slots
					// * because we know that they were not chosen
					currentColIdx = begIdx + groupSlotIds->size();

					break;
				}

				currentColIdx++;
			}
		}
	}

	OutputBuilder outputBuilder(builder);
	outputBuilder.add_version(1);
	outputBuilder.add_result(result_offset);

	auto rootOutput = outputBuilder.Finish();
	builder.Finish(rootOutput);

	std::ofstream out(outputPath, std::ios::binary);
	out.write(reinterpret_cast<const char *>(builder.GetBufferPointer()), builder.GetSize());
	out.close();
}

void processFile(const std::filesystem::path filePath, const std::filesystem::path outputPath) {
	mio::mmap_source roMap(filePath);

	auto payload = GetPayload(roMap.data());
	auto variables = model::VirtualModelVariablesMap(payload);

	Highs highs;
	highs.setOptionValue("output_flag", false);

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

	const HighsSolution &solution = highs.getSolution();
	const std::vector<double> &solutionColumns = solution.col_value;

	writeResult(outputPath, solutionColumns, payload, variables.userGroupPairCount());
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
			auto outputDist = config.outputPath() / path.filename();
			outputDist.replace_extension(OUTPUT_FILE_EXT);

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
