#include <algorithm>
#include <ranges>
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

Model::Model(const Payload &payload)
	: _payload(payload),
	  _idxOffsets(std::make_unique_for_overwrite<HighsInt[]>(payload.users()->size())),
	  _slotVarOffsets(std::make_unique_for_overwrite<HighsInt[]>(payload.slots()->size())) {

	const auto &payloadGroups = *payload.groups();

	_slotConflictMap = getSlotConflictMap();
	std::vector<tt::FBID> userSlotIds;

	std::unordered_map<tt::FBID, HighsInt> slotUserPairCount;
	slotUserPairCount.reserve(payload.slots()->size());

	for (const auto &&[i, userPtr] : std::views::enumerate(*payload.users())) {
		const auto &user = *userPtr;

		_idxOffsets[i] = _varCount;
		_userGroupPairCount += user.group_ids()->size();

		for (const auto groupId : *user.group_ids()) {
			const auto &group = *payloadGroups.LookupByKey(groupId);
			const auto &slotIds = *group.slot_ids();

			_varCount += group.slot_ids()->size();
			userSlotIds.insert(userSlotIds.end(), slotIds.begin(), slotIds.end());

			for (const auto slotId : slotIds)
				slotUserPairCount[slotId]++;
		}

		std::sort(userSlotIds.begin(), userSlotIds.end());

		addUserSlotConflictData(userSlotIds);

		userSlotIds.clear();
	}

	HighsInt currentOffset = 0;
	for (const auto slot : *payload.slots()) {
		_slotVarOffsets[currentOffset];
		currentOffset += slotUserPairCount[slot->id()];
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

std::vector<HighsVariable> Model::getChosenVariables(std::span<const double> columns) const {
	const auto &payloadGroups = *_payload.groups();

	std::vector<HighsVariable> result;
	result.reserve(_userGroupPairCount);

	std::size_t currentColIdx = 0;
	for (const auto user : *_payload.users()) {
		auto userId = user->id();

		for (const auto groupId : *user->group_ids()) {
			auto begIdx = currentColIdx;
			const auto &groupSlotIds = *payloadGroups.LookupByKey(groupId)->slot_ids();

			for (const auto slotId : groupSlotIds) {
				if (columns[currentColIdx] > 0.5) {
					result.push_back({userId, slotId});

					currentColIdx = begIdx + groupSlotIds.size();

					break;
				}

				currentColIdx++;
			}
		}
	}

	return result;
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

tt::ConstraintsData Model::buildConstraints() const {
	auto slotCount = _payload.slots()->size();

	// * one-slot-per-group | slot-capacity | slot-conflict
	auto totalRowCount = _userGroupPairCount + slotCount + _conflictingSlotsRowCount;
	auto totalVarCount = _varCount + _varCount + _conflictingSlotsVarCount;

	ConstraintsData data(totalRowCount, totalVarCount);

	ConstraintView oneSlotPerGroupConstraint(data, {0, _userGroupPairCount, 0, _varCount});
	ConstraintView slotCapacityConstraint(data, {_userGroupPairCount, slotCount, _varCount, _varCount});
	ConstraintView slotConflictConstraint(data, {_userGroupPairCount + slotCount, _conflictingSlotsRowCount, _varCount * 2, _conflictingSlotsVarCount});

	auto slotVarCount = std::make_unique<HighsInt[]>(slotCount);

	std::vector<std::pair<tt::FBID, HighsInt>> userSlotIds;

	std::size_t currentSlotOffset = 0;
	for (const auto &&[i, slot] : std::views::enumerate(*_payload.slots())) {
		slotCapacityConstraint.setRow(i, currentSlotOffset, -kHighsInf, slot->capacity());
		currentSlotOffset += _slotVarOffsets[i];
	}

	HighsInt currentVarIdx = 0;
	for (const auto user : *_payload.users()) {
		for (const auto groupId : *user->group_ids()) {
			oneSlotPerGroupConstraint.addRow(1, 1);

			for (const auto slotId : *_payload.groups()->LookupByKey(groupId)->slot_ids()) {
				oneSlotPerGroupConstraint.addVariable(currentVarIdx, 1);

				auto slotFixedIdx = getSlotFixedIdx(slotId);
				slotCapacityConstraint.setVariable(_slotVarOffsets[slotFixedIdx] + slotVarCount[slotFixedIdx], currentVarIdx, 1);
				slotVarCount[slotFixedIdx]++;

				userSlotIds.push_back({slotId, currentVarIdx});

				currentVarIdx++;
			}
		}

		std::sort(userSlotIds.begin(), userSlotIds.end());

		addUserSlotConflictRow(slotConflictConstraint, userSlotIds);

		userSlotIds.clear();
	}

	return data;
}

HighsLp Model::buildModel() const {
	auto constraints = buildConstraints();

	HighsLp lp;

	lp.num_col_ = _varCount;
	lp.col_lower_.assign(_varCount, 0.0);
	lp.col_upper_.assign(_varCount, 1.0);
	lp.col_cost_.assign(_varCount, 0.0);

	lp.integrality_.assign(_varCount, HighsVarType::kInteger);
	lp.sense_ = ObjSense::kMaximize;

	for (const auto userPref : *_payload.user_preferences()) {
		if (userPref->points() == 0)
			continue;

		auto idx = getVarIdx(*userPref);
		lp.col_cost_[idx] = userPref->points();
	}

	lp.row_lower_ = std::move(constraints.lowerBounds);
	lp.row_upper_ = std::move(constraints.upperBounds);

	lp.a_matrix_.format_ = MatrixFormat::kRowwise;
	lp.a_matrix_.num_row_ = constraints.rowCount;
	lp.a_matrix_.num_col_ = constraints.varCount;
	lp.a_matrix_.start_ = std::move(constraints.startIndices);
	lp.a_matrix_.index_ = std::move(constraints.varIndices);
	lp.a_matrix_.value_ = std::move(constraints.varCoefficients);

	lp.a_matrix_.ensureColwise();

	return lp;
}

} // namespace tt