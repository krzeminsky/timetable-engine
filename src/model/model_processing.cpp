#include <timetable_engine/engine.hpp>
#include <timetable_engine/model.hpp>

namespace model {

size_t ModelConstraintsData::rowVarSize() const { return this->rowVarIdx.size(); }
void ModelConstraintsData::pushLower(double val) { this->rowLower.push_back(val); }
void ModelConstraintsData::pushUpper(double val) { this->rowUpper.push_back(val); }
void ModelConstraintsData::pushStart(HighsInt val) { this->rowStart.push_back(val); }
void ModelConstraintsData::pushVarIdx(HighsInt val) { this->rowVarIdx.push_back(val); }
void ModelConstraintsData::pushValue(double val) { this->rowValue.push_back(val); }

std::tuple<ModelVariables, ModelConstraintsData> getModelData(const Payload *payload) {
	auto variables = ModelVariables();
	auto constraints = ModelConstraintsData();

	std::map<uint32_t, std::vector<HighsInt>> slotCapacityConstraints;
	auto conflictingSlots = engine::getConflictingSlotPairs(payload->slots());

	auto payloadGroups = payload->groups();

	for (const auto user : *payload->users()) {
		auto userId = user->id();

		for (const auto groupId : *user->group_ids()) {

			// * single-slot-per-group constraint
			// u - user, v - slot belonging to the group with 'groupId'
			// x(u, v_1) + x(u, v_2) + ... + x(u, v_n) = 1
			constraints.pushStart(constraints.rowVarSize());
			constraints.pushLower(1);
			constraints.pushUpper(1);

			for (const auto slotId : *payloadGroups->LookupByKey(groupId)->slot_ids()) {
				auto currentVarIdx = variables.size();

				variables.add(userId, slotId);

				// * add variable to the single-slot-per-group constraint
				constraints.pushVarIdx(currentVarIdx);
				constraints.pushValue(1);

				slotCapacityConstraints[slotId].push_back(currentVarIdx);
			}
		}
	}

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
			constraints.pushValue(1);
		}
	}

	constraints.pushStart(constraints.rowVarSize());

	return {std::move(variables), std::move(constraints)};
}

HighsLp buildModel(const UserPrefsVector *userPrefsVec, const ModelVariables &variables, ModelConstraintsData &&constraintsData) {
}

} // namespace model