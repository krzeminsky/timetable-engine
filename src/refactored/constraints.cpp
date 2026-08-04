#include <timetable_engine/refactored/constraints.hpp>

namespace tt {

ConstraintsData::ConstraintsData(std::size_t rowCount, std::size_t varCount)
	: lowerBounds(std::make_unique_for_overwrite<double[]>(rowCount)),
	  upperBounds(std::make_unique_for_overwrite<double[]>(rowCount)),
	  varIndices(std::make_unique_for_overwrite<HighsInt[]>(varCount)),
	  varCoefficients(std::make_unique_for_overwrite<double[]>(varCount)),
	  startIndices(std::make_unique_for_overwrite<HighsInt[]>(rowCount + 1)) {}

void ConstraintView::addRowWithLowerBound(double lowerBound) {
	_data.startIndices[_currentRow] = _currentVariable;
	_data.lowerBounds[_currentRow] = lowerBound;
	_data.upperBounds[_currentRow] = kHighsInf;

	_currentRow++;
}

void ConstraintView::addRowWithUpperBound(double upperBound) {
	_data.startIndices[_currentRow] = _currentVariable;
	_data.lowerBounds[_currentRow] = -kHighsInf;
	_data.upperBounds[_currentRow] = upperBound;

	_currentRow++;
}

void ConstraintView::addRow(double lowerBound, double upperBound) {
	_data.startIndices[_currentRow] = _currentVariable;
	_data.lowerBounds[_currentRow] = lowerBound;
	_data.upperBounds[_currentRow] = upperBound;

	_currentRow++;
}

void ConstraintView::addVariable(HighsInt idx, double coefficient) {
	_data.varIndices[_currentVariable] = idx;
	_data.varCoefficients[_currentVariable] = coefficient;

	_currentVariable++;
}

} // namespace tt