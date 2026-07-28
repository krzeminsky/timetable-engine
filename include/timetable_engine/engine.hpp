#pragma once

#include "payload_generated.h"
#include <map>
#include <vector>

namespace engine {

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

std::tuple<
	std::map<uint32_t, std::set<uint32_t>>,
	std::set<uint32_t>>
getSlotConflictMap(const SlotVector *vecPtr);

size_t getVariableCount(const Payload *payloadPtr);

} // namespace engine