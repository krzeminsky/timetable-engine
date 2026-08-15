#pragma once

#include <timetable_engine/payload_generated.h>
#include <timetable_engine/types.hpp>

namespace tt {

struct TimeIntervalEvent {
	const TimeInterval *interval;
	tt::FBID slotId = 0;
	tt::FBTime time = 0;
	bool isStart = false;

	bool operator<(const TimeIntervalEvent &other) const {
		if (time != other.time)
			return time < other.time;

		// * end needs to be processed before start
		return !isStart && isStart != other.isStart;
	}
};

bool doCyclesIntersect(const TimeInterval *a, const TimeInterval *b);

} // namespace tt