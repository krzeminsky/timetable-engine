#include <memory>
#include <timetable_engine/engine.hpp>
#include <timetable_engine/model.hpp>

namespace model {

void Constraint::addVar(HighsInt varIdx) {
	_rowVarIdx.push_back(varIdx);
}

// #####################################
// #####################################
// #####################################

UniformConstraint::UniformConstraint(double lowerBound, double upperBound, std::optional<size_t> rowCount = std::nullopt, std::optional<size_t> varCount = std::nullopt) {
	_lowerBound = lowerBound;
	_upperBound = upperBound;

	if (rowCount.has_value())
		_startIndices.reserve(rowCount.value() + 1);

	if (varCount.has_value())
		_rowVarIdx.reserve(varCount.value());
}

void UniformConstraint::addRow() {
	_startIndices.push_back(_rowVarIdx.size());
}

void UniformConstraint::addToModel(Highs &highs) {
	_startIndices.push_back(_rowVarIdx.size());

	auto rowCount = _startIndices.size() - 1;

	std::vector<double> lower(rowCount, _lowerBound);
	std::vector<double> upper(rowCount, _upperBound);
	std::vector<double> values(_rowVarIdx.size(), 1.0);

	highs.addRows(
		rowCount,
		lower.data(),
		upper.data(),
		_rowVarIdx.size(),
		_startIndices.data(),
		_rowVarIdx.data(),
		values.data());
}

// #####################################
// #####################################
// #####################################

UpperBoundedConstraint::UpperBoundedConstraint(std::optional<size_t> rowCount = std::nullopt, std::optional<size_t> varCount = std::nullopt) {
	if (rowCount.has_value()) {
		auto count = rowCount.value();

		_upperBounds.reserve(count);
		_startIndices.reserve(count + 1);
	}

	if (varCount.has_value())
		_rowVarIdx.reserve(varCount.value());
}

void UpperBoundedConstraint::addRow(double upperBound) {
	_startIndices.push_back(_rowVarIdx.size());
	_upperBounds.push_back(upperBound);
}

void UpperBoundedConstraint::addToModel(Highs &highs) {
	_startIndices.push_back(_rowVarIdx.size());

	auto rowCount = _startIndices.size() - 1;

	std::vector<double> lower(rowCount, -kHighsInf);
	std::vector<double> values(_rowVarIdx.size(), 1.0);

	highs.addRows(
		rowCount,
		lower.data(),
		_upperBounds.data(),
		_rowVarIdx.size(),
		_startIndices.data(),
		_rowVarIdx.data(),
		values.data());
}

// #####################################
// #####################################
// #####################################

std::vector<std::unique_ptr<Constraint>> buildConstraints(const Payload *payloadPtr, const VirtualModelVariablesMap &variables) {
	auto singleSlotPerGroupConstr = std::make_unique<UniformConstraint>(1, 1, variables.userGroupPairCount(), variables.size());

	auto payloadGroups = payloadPtr->groups();

	std::unordered_map<types::FBID, std::vector<HighsInt>> slotCapcityVariables;
	slotCapcityVariables.reserve(payloadPtr->slots()->size());

	auto slotConflictConstr = std::make_unique<UniformConstraint>(-kHighsInf, 1);

	auto [slotConflictMap, conflictSlots] = engine::getSlotConflictMap(payloadPtr->slots());

	std::set<types::FBID> userConflictSlots;

	std::size_t currentVarIdx = 0;
	for (const auto user : *payloadPtr->users()) {
		userConflictSlots.clear();
		auto userId = user->id();

		for (const auto groupId : *user->group_ids()) {
			singleSlotPerGroupConstr->addRow();

			for (const auto slotId : *payloadGroups->LookupByKey(groupId)->slot_ids()) {
				singleSlotPerGroupConstr->addVar(currentVarIdx);

				slotCapcityVariables[slotId].push_back(currentVarIdx);

				currentVarIdx++;

				if (conflictSlots.contains(slotId))
					userConflictSlots.insert(slotId);
			}
		}

		for (const auto slotId : userConflictSlots) {
			if (!slotConflictMap.contains(slotId))
				continue;

			slotConflictConstr->addRow();
			slotConflictConstr->addVar(variables.getVarIdx(userId, slotId));

			for (const auto otherSlotId : slotConflictMap.at(slotId))
				if (userConflictSlots.contains(otherSlotId))
					slotConflictConstr->addVar(variables.getVarIdx(userId, slotId));
		}
	}

	auto slotCapacityConstr = std::make_unique<UpperBoundedConstraint>(payloadPtr->slots()->size(), variables.size());

	for (const auto slot : *payloadPtr->slots()) {
		slotCapacityConstr->addRow(slot->capacity());

		for (const auto varIdx : slotCapcityVariables.at(slot->id()))
			slotCapacityConstr->addVar(varIdx);
	}

	std::vector<std::unique_ptr<Constraint>> result;
	result.reserve(3);

	result.push_back(std::move(singleSlotPerGroupConstr));
	result.push_back(std::move(slotCapacityConstr));
	result.push_back(std::move(slotConflictConstr));

	return result;
}

} // namespace model