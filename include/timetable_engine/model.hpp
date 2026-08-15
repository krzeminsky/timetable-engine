#pragma once

#include "highs.h"
#include <map>
#include <memory>
#include <span>
#include <timetable_engine/constraints.hpp>
#include <timetable_engine/payload_generated.h>
#include <timetable_engine/types.hpp>
#include <vector>

namespace tt {

struct HighsVariable {
	tt::FBID userId = 0;
	tt::FBID slotId = 0;
};

using SlotConflictMap = std::map<tt::FBID, std::set<tt::FBID>>;

class Model {
  private:
	std::unique_ptr<HighsInt[]> _idxOffsets;
	std::unique_ptr<HighsInt[]> _slotVarOffsets;

	std::size_t _varCount{0};
	std::size_t _userGroupPairCount{0};
	std::size_t _conflictingSlotsRowCount{0};
	std::size_t _conflictingSlotsVarCount{0};

	const Payload &_payload;
	SlotConflictMap _slotConflictMap;

	void addUserSlotConflictData(std::span<const tt::FBID> data);
	void addUserSlotConflictRow(ConstraintView &view, std::span<const std::pair<tt::FBID, HighsInt>> data) const;

	HighsInt getSlotFixedIdx(tt::FBID slotId) const;
	SlotConflictMap getSlotConflictMap() const;
	tt::ConstraintsData buildConstraints() const;

	HighsLp buildModel() const;

  public:
	Model(const Payload &payload);

	HighsInt getVarIdx(tt::FBID userId, tt::FBID slotId) const;
	HighsInt getVarIdx(const UserPreference &userPreference) const {
		return getVarIdx(userPreference.user_id(), userPreference.slot_id());
	}

	std::vector<HighsVariable> getChosenVariables(std::span<const double> columns) const;

	flatbuffers::DetachedBuffer run() const;

	std::span<const HighsInt> getIdxOffsets() const { return {_idxOffsets.get(), _payload.users()->size()}; }
	std::span<const HighsInt> getSlotVarOffsets() const { return {_slotVarOffsets.get(), _payload.slots()->size()}; }

	const SlotConflictMap &slotConflictMap() const { return _slotConflictMap; }

	std::size_t varCount() const { return _varCount; }
	std::size_t userGroupPairCount() const { return _userGroupPairCount; }
	std::size_t conflictingSlotsRowCount() const { return _conflictingSlotsRowCount; }
	std::size_t conflictingSlotsVarCount() const { return _conflictingSlotsVarCount; }
};

} // namespace tt