#include <timetable_engine/model.hpp>
#include <timetable_engine/time.hpp>

namespace tt {

SlotConflictMap Model::getSlotConflictMap() const {
	std::vector<TimeIntervalEvent> events;

	for (const auto slot : *_payload.slots()) {
		auto slotId = slot->id();

		for (const auto interval : *slot->intervals()) {
			events.push_back({interval, slotId, interval->start(), true});
			events.push_back({interval, slotId, interval->end(), false});
		}
	}

	std::sort(events.begin(), events.end());

	std::set<std::pair<tt::FBID, const TimeInterval *>> active;
	SlotConflictMap conflictMap;

	for (const auto &ev : events) {
		if (!ev.isStart) {
			active.erase({ev.slotId, ev.interval});
			continue;
		}

		for (const auto &[slotId, interval] : active)
			if (ev.slotId != slotId && doCyclesIntersect(ev.interval, interval))
				if (ev.slotId < slotId)
					conflictMap[ev.slotId].insert(slotId);
				else
					conflictMap[slotId].insert(ev.slotId);

		active.insert({ev.slotId, ev.interval});
	}

	return conflictMap;
}

void Model::addUserSlotConflictData(std::span<const tt::FBID> data) {
	for (auto currentIt = data.begin(); currentIt != data.end(); currentIt++) {
		const auto slotId = *currentIt;

		if (!_slotConflictMap.contains(slotId))
			continue;

		_conflictingSlotsRowCount++;
		_conflictingSlotsVarCount++;

		auto it = currentIt;
		for (const auto conflictingSlotId : _slotConflictMap.at(slotId)) {
			it = std::lower_bound(it, data.end(), conflictingSlotId);

			if (it == data.end())
				break;

			if (*it == conflictingSlotId)
				_conflictingSlotsVarCount++;
		}
	}
}

void Model::addUserSlotConflictRow(ConstraintView &view, std::span<const std::pair<tt::FBID, HighsInt>> data) const {
	for (auto currentIt = data.begin(); currentIt != data.end(); currentIt++) {
		const auto item = *currentIt;

		if (!_slotConflictMap.contains(item.first))
			continue;

		view.addRowWithUpperBound(1);
		view.addVariable(item.second, 1);

		auto it = currentIt;
		for (const auto conflictingSlotId : _slotConflictMap.at(item.first)) {
			it = std::lower_bound(it, data.end(), conflictingSlotId, [](const auto &pair, auto val) {
				return pair.first < val;
			});

			if (it == data.end())
				break;

			if (it->first == conflictingSlotId)
				view.addVariable(it->second, 1);
		}
	}
}

HighsInt Model::getSlotFixedIdx(tt::FBID slotId) const {
	const auto &slots = *_payload.slots();

	auto it = std::lower_bound(slots.begin(), slots.end(), slotId, [](const Slot *a, tt::FBID id) {
		return a->id() < id;
	});

	if (it != slots.end() && it->id() == slotId)
		return std::distance(slots.begin(), it);

	return -1;
}

}