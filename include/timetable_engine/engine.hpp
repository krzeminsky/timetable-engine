#pragma once

#include <map>
#include <timetable_engine/payload_generated.h>
#include <timetable_engine/types.hpp>
#include <vector>

namespace engine {

struct TimeIntervalEvent {
	const TimeInterval *intervalPtr;
	uint32_t slotId;
	uint16_t time;
	bool isStart;

	bool operator<(const TimeIntervalEvent &other) const {
		if (time != other.time)
			return time < other.time;

		// * end needs to be processed before start
		return !isStart && isStart != other.isStart;
	}
};

bool doCyclesIntersect(const TimeInterval *a, const TimeInterval *b);

std::tuple<
	std::map<types::FBID, std::set<types::FBID>>,
	std::set<types::FBID>>
getSlotConflictMap(const types::SlotVector *vecPtr);

} // namespace engine