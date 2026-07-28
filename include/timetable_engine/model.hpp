#pragma once

/*
#include "highs.h"
#include "payload_generated.h"
#include <tuple>
#include <vector>

namespace model {

using UserPrefsVector = flatbuffers::Vector<flatbuffers::Offset<UserPreference>>;

struct ModelConstraintsData {
	std::vector<double> rowLower;
	std::vector<double> rowUpper;
	std::vector<HighsInt> rowStart;
	std::vector<HighsInt> rowVarIdx;
	std::vector<double> rowValue;

	size_t rowVarSize() const;
	void pushLower(double);
	void pushUpper(double);
	void pushStart(HighsInt);
	void pushVarIdx(HighsInt);
	void pushValue(double);
	void shrink();
};

struct MatrixIdx {
	uint32_t userId;
	uint32_t slotId;
};

class ModelVariables {
  private:
	std::vector<MatrixIdx> _indices;

  public:
	void add(uint32_t userId, uint32_t slotId);

	size_t findIdx(uint32_t userId, uint32_t slotId) const;

	const MatrixIdx &get(size_t idx) const;

	size_t size() const;

	void shrink();
};

std::tuple<ModelVariables, ModelConstraintsData> getModelData(const Payload *payload);

HighsLp buildModel(const UserPrefsVector *userPrefsVec, const ModelVariables &variables, ModelConstraintsData &&constraintsData);

} // namespace model
 */

#include "highs.h"
#include "payload_generated.h"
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

class VirtualModelVariablesMap {
  private:
	std::vector<HighsInt> _offsets;
	std::unordered_map<types::FBID, const types::FBIntVector *> _groupSlots;

	std::size_t _varCount;
	const types::UserVector *_usersPtr;

  public:
	VirtualModelVariablesMap(const Payload *payloadPtr);

	HighsInt getVarIdx(const types::FBID userId, const types::FBID slotId);

	std::size_t size() const;
};

std::vector<std::unique_ptr<Constraint>> buildConstraints(const Payload *payloadPtr, const size_t variablesCount);

} // namespace model