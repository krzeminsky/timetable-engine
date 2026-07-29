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

std::generator<HighsVariable> VirtualModelVariablesMap::getChosenVariables(const std::vector<double> &columns) const {
	auto payloadGroups = _payloadPtr->groups();

	std::size_t currentColIdx = 0;
	for (const auto user : *_payloadPtr->users()) {
		auto userId = user->id();

		for (const auto groupId : *user->group_ids()) {
			auto begIdx = currentColIdx;
			auto groupSlotIds = payloadGroups->LookupByKey(groupId)->slot_ids();

			for (const auto slotId : *groupSlotIds) {
				if (columns[currentColIdx] > 0.5) {
					co_yield {userId, slotId};

					currentColIdx = begIdx + groupSlotIds->size();

					break;
				}

				currentColIdx++;
			}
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