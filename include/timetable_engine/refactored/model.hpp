#pragma once

#include "highs.h"
#include <generator>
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

class Model {
  private:
	std::vector<HighsInt> _idxOffsets;

	std::size_t _varCount;
	std::size_t _userGroupPairCount;
	std::size_t _conflictingSlotsPairCount;

	const Payload *_payload;

  public:
	Model(const Payload *payload);

	HighsInt getVarIdx(tt::FBID userId, tt::FBID slotId) const;
	HighsInt getVarIdx(const UserPreference *userPreference) const;

	std::generator<HighsVariable> getChosenVariables(std::span<const double> columns) const;

	tt::ConstraintsData buildConstraints() const;
	HighsLp buildModel() const;

	std::span<const HighsInt> getIdxOffsets() const { return _idxOffsets; }

	std::size_t varCount() const { return _varCount; }
	std::size_t userGroupPairCount() const { return _userGroupPairCount; }
	std::size_t conflictingSlotsPairCount() const { return _conflictingSlotsPairCount; }
};

} // namespace tt