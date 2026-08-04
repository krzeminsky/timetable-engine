#pragma once

#include "highs.h"
#include <generator>
#include <map>
#include <memory>
#include <span>
#include <timetable_engine/payload_generated.h>
#include <timetable_engine/refactored/constraints.hpp>
#include <timetable_engine/refactored/types.hpp>
#include <vector>

namespace tt {

struct HighsVariable {
	tt::FBID userId;
	tt::FBID slotId;
};

struct SlotConflictModelData {
	std::size_t varCount;
	std::size_t rowCount;
};

using SlotConflictMap = std::map<tt::FBID, std::set<tt::FBID>>;

class Model {
  private:
	std::unique_ptr<HighsInt[]> _idxOffsets;

	std::size_t _varCount;
	std::size_t _userGroupPairCount;
	std::size_t _conflictingSlotsRowCount;
	std::size_t _conflictingSlotsVarCount;

	const Payload &_payload;

	SlotConflictModelData getUserSlotConflictData(const SlotConflictMap &slotConflictMap, std::span<const tt::FBID> data) const;
	SlotConflictMap getSlotConflictMap() const;
	tt::ConstraintsData buildConstraints() const;

  public:
	Model(const Payload &payload);

	HighsInt getVarIdx(tt::FBID userId, tt::FBID slotId) const;
	HighsInt getVarIdx(const UserPreference &userPreference) const;

	std::generator<HighsVariable> getChosenVariables(std::span<const double> columns) const;

	HighsLp buildModel() const;

	std::span<const HighsInt> getIdxOffsets() const {
		return {_idxOffsets.get(), _payload.users()->size()};
	}

	std::size_t varCount() const { return _varCount; }
	std::size_t userGroupPairCount() const { return _userGroupPairCount; }
	std::size_t conflictingSlotsRowCount() const { return _conflictingSlotsRowCount; }
	std::size_t conflictingSlotsVarCount() const { return _conflictingSlotsVarCount; }
};

} // namespace tt