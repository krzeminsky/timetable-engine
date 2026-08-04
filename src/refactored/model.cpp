#include <algorithm>
#include <ranges>
#include <timetable_engine/refactored/model.hpp>
#include <timetable_engine/refactored/time.hpp>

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

SlotConflictModelData Model::getUserSlotConflictData(const SlotConflictMap &conflictMap, std::span<const tt::FBID> data) const {
	std::size_t varCount = 0;
	std::size_t rowCount = 0;

	for (auto currentIt = data.begin(); currentIt != data.end(); currentIt++) {
		const auto slotId = *currentIt;

		if (!conflictMap.contains(slotId))
			continue;

		auto startingVarCount = varCount;

		auto it = currentIt;
		for (const auto conflictingSlotId : conflictMap.at(slotId)) {
			it = std::lower_bound(it, data.end(), conflictingSlotId);

			if (it == data.end())
				break;

			if (*it == conflictingSlotId)
				varCount++;
		}

		// * if >0 variables where added then we create the row and add (currentIt) to the row
		if (varCount != startingVarCount) {
			rowCount++;
			varCount++;
		}
	}

	return {varCount, rowCount};
}

Model::Model(const Payload &payload)
	: _payload(payload), _idxOffsets(std::make_unique_for_overwrite<HighsInt[]>(payload.users()->size())) {

	const auto &payloadGroups = *payload.groups();

	auto slotConflictMap = getSlotConflictMap();
	std::vector<tt::FBID> userSlotIds;

	for (const auto &&[i, userPtr] : std::views::enumerate(*payload.users())) {
		const auto &user = *userPtr;

		_idxOffsets[i] = _varCount;
		_userGroupPairCount += user.group_ids()->size();

		for (const auto groupId : *user.group_ids()) {
			const auto &group = *payloadGroups.LookupByKey(groupId);
			const auto &slotIds = *group.slot_ids();

			_varCount += group.slot_ids()->size();
			userSlotIds.insert(userSlotIds.end(), slotIds.begin(), slotIds.end());
		}

		std::sort(userSlotIds.begin(), userSlotIds.end());

		auto slotConflictData = getUserSlotConflictData(slotConflictMap, userSlotIds);
		_conflictingSlotsRowCount += slotConflictData.rowCount;
		_conflictingSlotsVarCount += slotConflictData.varCount;

		userSlotIds.clear();
	}
}

HighsInt Model::getVarIdx(tt::FBID userId, tt::FBID slotId) const {
	const auto &users = *_payload.users();

	auto userIt = std::lower_bound(users.begin(), users.end(), userId, [](const User *a, tt::FBID id) {
		return a->id() < id;
	});

	if (userIt == users.end() || userIt->id() != userId)
		return -1;

	std::size_t userIdx = std::distance(users.begin(), userIt);

	std::size_t result = _idxOffsets[userIdx];

	const auto &payloadGroups = *_payload.groups();

	for (const auto groupId : *userIt->group_ids()) {
		for (const auto id : *payloadGroups.LookupByKey(groupId)->slot_ids()) {
			if (id == slotId)
				return result;
			result++;
		}
	}

	return -1;
}

HighsInt Model::getVarIdx(const UserPreference &userPreference) const {
	return getVarIdx(userPreference.user_id(), userPreference.slot_id());
}

std::generator<HighsVariable> Model::getChosenVariables(std::span<const double> columns) const {
	const auto &payloadGroups = *_payload.groups();

	std::size_t currentColIdx = 0;
	for (const auto user : *_payload.users()) {
		auto userId = user->id();

		for (const auto groupId : *user->group_ids()) {
			auto begIdx = currentColIdx;
			const auto &groupSlotIds = *payloadGroups.LookupByKey(groupId)->slot_ids();

			for (const auto slotId : groupSlotIds) {
				if (columns[currentColIdx] > 0.5) {
					co_yield {userId, slotId};

					currentColIdx = begIdx + groupSlotIds.size();

					break;
				}

				currentColIdx++;
			}
		}
	}
}

} // namespace tt