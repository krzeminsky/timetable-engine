#include <numeric>
#include <timetable_engine/engine.hpp>

namespace engine {

bool doCyclesIntersect(const TimeInterval *a, const TimeInterval *b) {
	auto offsetA = a->week_offset();
	auto periodA = a->week_period();

	auto offsetB = b->week_offset();
	auto periodB = b->week_period();

	// * S1 + C1 * K1 = S2 + C2 * K2
	// * S1, S1 - week offsets
	// * C1, C2 - cycle lengths
	return (std::gcd(periodA, periodB) == 0) ? (offsetA == offsetB) : ((offsetB - offsetA) % std::gcd(periodA, periodB) == 0);
}

std::tuple<
	std::map<types::FBID, std::set<types::FBID>>,
	std::set<types::FBID>>
getSlotConflictMap(const types::SlotVector *payloadSlots) {
	std::vector<TimeIntervalEvent> events;

	for (const auto slot : *payloadSlots) {
		const auto slotId = slot->id();

		for (const auto interval : *slot->intervals()) {
			events.push_back({interval, slotId, interval->start(), true});
			events.push_back({interval, slotId, interval->end(), false});
		}
	}

	std::sort(events.begin(), events.end());

	std::set<std::pair<types::FBID, const TimeInterval *>> active;

	std::set<types::FBID> conflictingSlots;
	std::map<types::FBID, std::set<types::FBID>> conflictMap;

	for (const auto &ev : events) {
		if (!ev.isStart) {
			active.erase({ev.slotId, ev.intervalPtr});
			continue;
		}

		for (const auto &[slotId, intervalPtr] : active) {
			if (ev.slotId != slotId && doCyclesIntersect(ev.intervalPtr, intervalPtr)) {
				if (ev.slotId < slotId)
					conflictMap[ev.slotId].insert(slotId);
				else
					conflictMap[slotId].insert(ev.slotId);

				conflictingSlots.insert(slotId);
				conflictingSlots.insert(ev.slotId);
			}
		}

		active.insert({ev.slotId, ev.intervalPtr});
	}

	return {std::move(conflictMap), std::move(conflictingSlots)};
}

} // namespace engine