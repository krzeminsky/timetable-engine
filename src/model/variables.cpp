#include <algorithm>
#include <timetable_engine/model.hpp>

namespace model {

VirtualModelVariablesMap::VirtualModelVariablesMap(const Payload *payloadPtr) {
	auto payloadUsers = payloadPtr->users();
	auto payloadGroups = payloadPtr->groups();

	_offsets.reserve(payloadUsers->size());

	_payloadPtr = payloadPtr;

	for (const auto user : *payloadUsers) {
		_offsets.push_back(_varCount);
		_userGroupPairCount += user->group_ids()->size();

		for (const auto groupId : *user->group_ids())
			_varCount += payloadGroups->LookupByKey(groupId)->slot_ids()->size();
	}
}

HighsInt VirtualModelVariablesMap::getVarIdx(const types::FBID userId, const types::FBID slotId) const {
	auto usersPtr = _payloadPtr->users();

	auto userIt = std::lower_bound(usersPtr->begin(), usersPtr->end(), userId, [](const User *a, types::FBID id) {
		return a->id() < id;
	});

	if (userIt == usersPtr->end() || userIt->id() != userId)
		return -1;

	std::size_t userIdx = std::distance(usersPtr->begin(), userIt);

	std::size_t result = _offsets[userIdx];

	auto payloadGroups = _payloadPtr->groups();

	for (const auto groupId : *userIt->group_ids()) {
		for (const auto id : *payloadGroups->LookupByKey(groupId)->slot_ids()) {
			if (id == slotId)
				return result;
			result++;
		}
	}

	return -1;
}

HighsVariable VirtualModelVariablesMap::getVar(const std::size_t targetIdx) const {
	auto it = std::lower_bound(_offsets.begin(), _offsets.end(), targetIdx);

	if (it == _offsets.end())
		return {-1, -1};

	auto idx = std::distance(_offsets.begin(), it);
	auto user = (*_payloadPtr->users())[idx];

	auto currentIdx = _offsets[idx];
	for (const auto groupId : *user->group_ids()) {
		auto group = _payloadPtr->groups()->LookupByKey(groupId);
		auto slotCount = group->slot_ids()->size();

		if (currentIdx + slotCount <= targetIdx) {
			currentIdx += slotCount;
			continue;
		}

		for (const auto slotId : *group->slot_ids()) {
			if (currentIdx == targetIdx)
				return {user->id(), slotId};

			currentIdx++;
		}
	}
}

std::size_t VirtualModelVariablesMap::size() const {
	return _varCount;
}

std::size_t VirtualModelVariablesMap::userGroupPairCount() const {
	return _userGroupPairCount;
}

} // namespace model