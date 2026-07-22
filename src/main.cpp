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

// TODO: refactor into multiple functions
// TODO: move functions into separate files to avoid clutter in main.cpp
// TODO: ^ maybe encapsulate these functions in a class, *maybe*
void processFile(const std::filesystem::path filePath) {
	mio::mmap_source roMap(filePath);

	auto payload = GetPayload(roMap.data());

	Highs highs;
	highs.setOptionValue("output_flag", false);

	auto payloadGroups = payload->groups();

	std::vector<HighsIdx> highsIndices;

	// ! questionable memory usage but most constraints are done in one O(|Users| * |Groups| * |Slots|) loop
	// ! if memory usage will be to high, switch to multiple O(...) loops
	std::vector<double> rowLower;
	std::vector<double> rowUpper;
	std::vector<HighsInt> rowStart;
	std::vector<HighsInt> rowVarIdx;
	std::vector<double> rowValue;

	std::map<int, std::vector<HighsInt>> slotCapacityConstraints;

	auto payloadUsers = payload->users();
	auto userCount = payloadUsers->size();

	// * Constraint 1: User can be asigned to only 1 slot in a group
	// * Constraint 2: Slot can have a max'Capacity' asigned users
	// TODO:
	// * Constraint 3: Users cannot be assigned to conflicting slots

	size_t currentIdx = 0;
	for (const auto user : *payloadUsers) {
		auto userId = user->id();

		for (const auto groupId : *user->group_ids()) {
			// * C1
			rowLower.push_back(1);
			rowUpper.push_back(1);
			rowStart.push_back(rowVarIdx.size());

			for (const auto slotId : *payloadGroups->LookupByKey(groupId)->slot_ids()) {
				highsIndices.push_back({userId, slotId});

				// * C1
				rowVarIdx.push_back(currentIdx);
				rowValue.push_back(1);

				// * C2
				slotCapacityConstraints[slotId].push_back(currentIdx);

				currentIdx++;
			}
		}
	}

	// * C2
	for (const auto slot : *payload->slots()) {
		rowLower.push_back(-kHighsInf);
		rowUpper.push_back(slot->capacity());
		rowStart.push_back(rowVarIdx.size());

		for (const auto varIdx : slotCapacityConstraints[slot->id()]) {
			rowVarIdx.push_back(varIdx);
			rowValue.push_back(1);
		}
	}

	// !
	rowStart.push_back(rowVarIdx.size());
	// !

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

	highs.addRows(rowLower.size(), rowLower.data(), rowUpper.data(), rowVarIdx.size(), rowStart.data(), rowVarIdx.data(), rowValue.data());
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
