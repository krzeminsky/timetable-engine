#include <algorithm>
#include <ranges>
#include <timetable_engine/filesystem.hpp>
#include <timetable_engine/model.hpp>
#include <timetable_engine/time.hpp>

namespace tt {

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
	for (const auto &&[i, slot] : std::views::enumerate(*payload.slots())) {
		_slotVarOffsets[i] = currentOffset;
		currentOffset += slotUserPairCount[slot->id()];
	}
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

	for (const auto &&[i, slot] : std::views::enumerate(*_payload.slots()))
		slotCapacityConstraint.setRow(i, _slotVarOffsets[i], -kHighsInf, slot->capacity());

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
	lp.num_row_ = constraints.rowCount;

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
	lp.a_matrix_.num_col_ = _varCount;

	lp.a_matrix_.start_ = std::move(constraints.startIndices);
	lp.a_matrix_.index_ = std::move(constraints.varIndices);
	lp.a_matrix_.value_ = std::move(constraints.varCoefficients);

	lp.a_matrix_.ensureColwise();

	return lp;
}

flatbuffers::DetachedBuffer Model::run() const {
	Highs highs;
	highs.setOptionValue("output_flag", false);

	highs.passModel(buildModel());

	auto status = highs.run();
	if (status == HighsStatus::kError)
		throw std::runtime_error("Solver failed to start");

	auto modelStatus = highs.getModelStatus();
	if (modelStatus != HighsModelStatus::kOptimal)
		throw std::runtime_error(std::format(
			"Solver could not find the optimal solution. Status: {}",
			highs.modelStatusToString(modelStatus)));

	const HighsSolution &solution = highs.getSolution();

	return tt::getOutputBuffer(*this, solution.col_value);
}

} // namespace tt