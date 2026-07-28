#include <algorithm>
#include <timetable_engine/model.hpp>

namespace model {

VirtualModelVariablesMap::VirtualModelVariablesMap(const Payload *payloadPtr) {
	auto payloadUsers = payloadPtr->users();
	auto payloadGroups = payloadPtr->groups();

	_offsets.reserve(payloadUsers->size());
	_groupSlots.reserve(payloadGroups->size());

	_usersPtr = payloadUsers;

	for (auto const group : *payloadGroups)
		_groupSlots[group->id()] = group->slot_ids();

	for (const auto user : *payloadUsers) {
		_offsets.push_back(_varCount);

		for (const auto groupId : *user->group_ids())
			_varCount += _groupSlots[groupId]->size();
	}
}

HighsInt VirtualModelVariablesMap::getVarIdx(const types::FBID userId, const types::FBID slotId) {
	auto userIt = std::lower_bound(_usersPtr->begin(), _usersPtr->end(), userId, [](const User *a, types::FBID id) {
		return a->id() < id;
	});

	if (userIt == _usersPtr->end() || userIt->id() != userId)
		return -1;

	std::size_t userIdx = std::distance(_usersPtr->begin(), userIt);

	std::size_t result = _offsets[userIdx];

	for (const auto groupId : *userIt->group_ids()) {
		for (const auto id : *_groupSlots[groupId]) {
			if (id == slotId)
				return result;
			result++;
		}
	}

	return -1;
}

std::size_t VirtualModelVariablesMap::size() const {
	return _varCount;
}

} // namespace model