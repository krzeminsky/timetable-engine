#pragma once

#include "payload_generated.h"
#include <vector>

namespace Engine {

using SlotVector = flatbuffers::Vector<flatbuffers::Offset<Slot>>;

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

std::set<std::pair<uint32_t, uint32_t>> getConflictingSlotPairs(const SlotVector *vecPtr);

} // namespace Engine