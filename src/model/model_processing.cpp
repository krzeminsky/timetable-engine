/*
#include <timetable_engine/engine.hpp>
#include <timetable_engine/model.hpp>

namespace model {

size_t ModelConstraintsData::rowVarSize() const { return this->rowVarIdx.size(); }
void ModelConstraintsData::pushLower(double val) { this->rowLower.push_back(val); }
void ModelConstraintsData::pushUpper(double val) { this->rowUpper.push_back(val); }
void ModelConstraintsData::pushStart(HighsInt val) { this->rowStart.push_back(val); }
void ModelConstraintsData::pushVarIdx(HighsInt val) { this->rowVarIdx.push_back(val); }
void ModelConstraintsData::pushValue(double val) { this->rowValue.push_back(val); }
void ModelConstraintsData::shrink() {
	this->rowLower.shrink_to_fit();
	this->rowUpper.shrink_to_fit();
	this->rowStart.shrink_to_fit();
	this->rowVarIdx.shrink_to_fit();
	this->rowValue.shrink_to_fit();
}

std::tuple<ModelVariables, ModelConstraintsData> getModelData(const Payload *payload) {
	auto variables = ModelVariables();
	auto constraints = ModelConstraintsData();

	std::map<uint32_t, std::vector<HighsInt>> slotCapacityConstraints;
	auto [slotConflictMap, conflictSlots] = engine::getSlotConflictMap(payload->slots());

	auto payloadGroups = payload->groups();

	std::map<uint32_t, size_t> userConflicingSlotsMap;
	std::vector<size_t> userConflictingSlotsVarIndices;

	for (const auto user : *payload->users()) {
		auto userId = user->id();

		for (const auto groupId : *user->group_ids()) {

			// * single-slot-per-group constraint
			// u - user, v - slot belonging to the group with 'groupId'
			// x(u, v_1) + x(u, v_2) + ... + x(u, v_n) = 1
			constraints.pushStart(constraints.rowVarSize());
			constraints.pushLower(1);

			for (const auto slotId : *payloadGroups->LookupByKey(groupId)->slot_ids()) {
				auto currentVarIdx = variables.size();

				variables.add(userId, slotId);

				// * add variable to the single-slot-per-group constraint
				constraints.pushVarIdx(currentVarIdx);

				slotCapacityConstraints[slotId].push_back(currentVarIdx);

				if (conflictSlots.contains(slotId))
					userConflicingSlotsMap[slotId] = currentVarIdx;
			}
		}

		// * conflicting-slots-exclusivity constraint
		// u - user, v - conflicting slot
		// -inf <= x(u, v_1) + x(u, v_2) + ... + x(u, v_n) <= 1

		for (const auto &[slotId, varIdx] : userConflicingSlotsMap) {
			if (!slotConflictMap.contains(slotId))
				continue;

			for (const auto otherSlotId : slotConflictMap[slotId])
				if (userConflicingSlotsMap.contains(otherSlotId))
					userConflictingSlotsVarIndices.push_back(userConflicingSlotsMap[otherSlotId]);

			if (userConflictingSlotsVarIndices.size() > 0) {
				userConflictingSlotsVarIndices.push_back(varIdx);

				constraints.pushStart(constraints.rowVarSize());
				constraints.pushLower(-kHighsInf);

				constraints.rowVarIdx.reserve(constraints.rowVarSize() + userConflictingSlotsVarIndices.size());

				constraints.rowVarIdx.insert(
					constraints.rowVarIdx.end(),
					userConflictingSlotsVarIndices.begin(),
					userConflictingSlotsVarIndices.end());
			}

			userConflictingSlotsVarIndices.clear();
		}

		userConflicingSlotsMap.clear();
	}

	constraints.rowUpper = std::vector<double>(constraints.rowStart.size(), 1);

	variables.shrink();

	for (const auto slot : *payload->slots()) {

		// * slot-capacity constraint
		// u - any user that can be asigned to the slot, v - slot
		// -inf <= x(u_1, v) + x(u_2, v) + ... + x(u_n, v) <= slot.capacity
		constraints.pushStart(constraints.rowVarSize());
		constraints.pushLower(-kHighsInf);
		constraints.pushUpper(slot->capacity());

		for (const auto varIdx : slotCapacityConstraints[slot->id()]) {
			// * add variable to the slot-capacity constraint
			constraints.pushVarIdx(varIdx);
		}
	}

	constraints.rowValue = std::vector<double>(constraints.rowVarSize(), 1);
	constraints.pushStart(constraints.rowVarSize());

	constraints.shrink();

	return {std::move(variables), std::move(constraints)};
}

HighsLp buildModel(const UserPrefsVector *userPrefsVec, const ModelVariables &variables, ModelConstraintsData &&constraintsData) {
}

} // namespace model
 */