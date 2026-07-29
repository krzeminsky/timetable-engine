#include <memory>
#include <stdexcept>
#include <timetable_engine/model.hpp>

namespace model {

void buildModel(Highs &highs, const Payload *payloadPtr, const VirtualModelVariablesMap &variables) {
	highs.clearModel();

	auto constraints = buildConstraints(payloadPtr, variables);

	auto varCount = variables.size();

	HighsLp lp;

	lp.num_col_ = varCount;
	lp.col_lower_.assign(varCount, 0.0);
	lp.col_upper_.assign(varCount, 1.0);
	lp.col_cost_.assign(varCount, 0.0);

	lp.integrality_.assign(varCount, HighsVarType::kInteger);
	lp.sense_ = ObjSense::kMaximize;

	for (const auto userPref : *payloadPtr->user_preferences()) {
		auto idx = variables.getVarIdx(userPref->user_id(), userPref->slot_id());

		if (idx == -1) {
			throw std::out_of_range(std::format(
				"Couldn't find variable idx: userId {}, slotId {}",
				userPref->user_id(),
				userPref->slot_id()));
		}

		lp.col_cost_[idx] = userPref->points();
	}

	highs.passModel(lp);

	for (const auto &constr : constraints)
		constr->addToModel(highs);
}

} // namespace model