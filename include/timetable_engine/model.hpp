#pragma once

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

struct SlotVariableIdx {
	size_t variableIdx;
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