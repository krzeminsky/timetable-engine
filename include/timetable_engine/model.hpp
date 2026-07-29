#pragma once

#include "highs.h"
#include "payload_generated.h"
#include <generator>
#include <optional>
#include <timetable_engine/types.hpp>
#include <vector>

namespace model {

class Constraint {
  protected:
	std::vector<HighsInt> _rowVarIdx;

  public:
	virtual ~Constraint() = default;

	virtual void addToModel(Highs &highs) = 0;

	void addVar(HighsInt varIdx);
};

class UniformConstraint : public Constraint {
  private:
	double _lowerBound;
	double _upperBound;
	std::vector<HighsInt> _startIndices;

  public:
	UniformConstraint(
		double lowerBound,
		double upperBound,
		std::optional<size_t> rowCount = std::nullopt,
		std::optional<size_t> varCount = std::nullopt);

	void addToModel(Highs &highs) override;

	void addRow();
};

class UpperBoundedConstraint : public Constraint {
  private:
	std::vector<double> _upperBounds;
	std::vector<HighsInt> _startIndices;

  public:
	explicit UpperBoundedConstraint(
		std::optional<size_t> rowCount = std::nullopt,
		std::optional<size_t> varCount = std::nullopt);

	void addToModel(Highs &highs) override;

	void addRow(double upperBound);
};

struct HighsVariable {
	types::FBID userId;
	types::FBID slotId;
};

class VirtualModelVariablesMap {
  private:
	std::vector<HighsInt> _offsets;

	std::size_t _varCount;
	std::size_t _userGroupPairCount;
	const Payload *_payloadPtr;

  public:
	VirtualModelVariablesMap(const Payload *payloadPtr);

	HighsInt getVarIdx(const types::FBID userId, const types::FBID slotId) const;
	std::generator<HighsVariable> getChosenVariables(const std::vector<double> &columns) const;

	std::size_t size() const;
	std::size_t userGroupPairCount() const;
};

using ConstraintPtr = std::unique_ptr<Constraint>;

std::vector<ConstraintPtr> buildConstraints(const Payload *payloadPtr, const VirtualModelVariablesMap &variables);

void buildModel(Highs &highs, const Payload *payloadPtr, const VirtualModelVariablesMap &variables);

} // namespace model