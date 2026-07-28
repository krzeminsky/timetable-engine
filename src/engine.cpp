#include <map>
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
	std::map<uint32_t, std::set<uint32_t>>,
	std::set<uint32_t>>
getSlotConflictMap(const SlotVector *payloadSlots) {
	std::vector<TimeIntervalEvent> events;

	for (const auto slot : *payloadSlots) {
		const auto slotId = slot->id();

		for (const auto interval : *slot->intervals()) {
			events.push_back({interval, slotId, interval->start(), true});
			events.push_back({interval, slotId, interval->end(), false});
		}
	}

	std::sort(events.begin(), events.end());

	std::set<std::pair<uint32_t, const TimeInterval *>> active;

	std::set<uint32_t> conflictingSlots;
	std::map<uint32_t, std::set<uint32_t>> conflictMap;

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

size_t getVariableCount(const Payload *payloadPtr) {
	size_t res = 0;

	std::unordered_map<uint32_t, uint32_t> groupSlotCount;
	groupSlotCount.reserve(payloadPtr->groups()->size());

	for (const auto group : *payloadPtr->groups())
		groupSlotCount[group->id()] = group->slot_ids()->size();

	for (const auto user : *payloadPtr->users())
		for (const auto groupId : *user->group_ids())
			res += groupSlotCount[groupId];

	return res;
}

} // namespace engine