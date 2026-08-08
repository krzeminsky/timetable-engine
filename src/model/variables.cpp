#include <timetable_engine/model.hpp>

namespace tt {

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

}