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

} // namespace model