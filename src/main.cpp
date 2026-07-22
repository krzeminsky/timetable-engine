#include "highs.h"
#include <algorithm>
#include <iostream>
#include <mio/mmap.hpp>
#include <timetable_engine/config.hpp>
#include <timetable_engine/logger.hpp>
#include <timetable_engine/payload_generated.h>
#include <vector>

inline constexpr std::string_view TARGET_FILE_EXT = ".ttinput";

struct HighsIdx {
	size_t userId;
	size_t slotId;
};

size_t findHighsIdx(const std::vector<HighsIdx> &vec, const size_t userId, const size_t slotId) {
	auto elCount = vec.size();

	size_t low = 0;
	size_t high = elCount;

	size_t firstMatch = elCount;

	while (low < high) {
		size_t mid = low + (high - low) / 2;

		if (vec[mid].userId < userId)
			low = mid + 1;
		else if (userId < vec[mid].userId)
			high = mid;
		else {
			firstMatch = mid;
			break;
		}
	}

	if (firstMatch == elCount)
		return elCount;

	for (size_t i = firstMatch; i < elCount && vec[i].userId == userId; i++)
		if (vec[i].slotId == slotId)
			return i;

	for (size_t i = firstMatch; i > 0 && vec[i].userId == userId; i--)
		if (vec[i].slotId == slotId)
			return i;

	if (vec[0].slotId == slotId)
		return 0;

	return elCount;
}

void processFile(const std::filesystem::path filePath) {
	mio::mmap_source roMap(filePath);

	auto payload = GetPayload(roMap.data());

	Highs highs;
	highs.setOptionValue("output_flag", false);

	auto paylaodGroups = payload->groups();
	std::vector<HighsIdx> highsIndices;

	for (const auto user : *payload->users()) {
		auto userId = user->id();

		for (const auto groupId : *user->group_ids()) {
			auto group = paylaodGroups->LookupByKey(groupId);

			for (const auto slotId : *group->slot_ids())
				highsIndices.push_back({userId, slotId});
		}
	}

	highsIndices.shrink_to_fit();
	auto totalVariables = highsIndices.size();

	HighsLp lp;
	lp.num_col_ = totalVariables;
	lp.col_lower_.assign(totalVariables, 0.0);
	lp.col_upper_.assign(totalVariables, 1.0);
	lp.col_cost_.assign(totalVariables, 0.0);

	for (const auto userPreference : *payload->user_preferences()) {
		auto idx = findHighsIdx(highsIndices, userPreference->user_id(), userPreference->slot_id());

		lp.col_cost_[idx] = userPreference->points();
	}

	lp.integrality_.assign(totalVariables, HighsVarType::kInteger);
	lp.sense_ = ObjSense::kMaximize;

	highs.passModel(lp);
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
