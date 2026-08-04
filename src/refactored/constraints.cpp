#include <timetable_engine/refactored/constraints.hpp>

namespace tt {

ConstraintsData::ConstraintsData(std::size_t _rowCount, std::size_t _varCount)
	: lowerBounds(std::make_unique_for_overwrite<double[]>(_rowCount)),
	  upperBounds(std::make_unique_for_overwrite<double[]>(_rowCount)),
	  varIndices(std::make_unique_for_overwrite<HighsInt[]>(_varCount)),
	  varCoefficients(std::make_unique_for_overwrite<double[]>(_varCount)),
	  startIndices(std::make_unique_for_overwrite<HighsInt[]>(_rowCount + 1)),
	  rowCount(_rowCount),
	  varCount(_varCount) {}

ConstraintView::ConstraintView(const ConstraintsData &data)
	: _lowerBounds({data.lowerBounds.get(), data.rowCount}),
	  _upperBounds({data.upperBounds.get(), data.rowCount}),
	  _varIndices({data.varIndices.get(), data.varCount}),
	  _varCoefficients({data.varCoefficients.get(), data.varCount}),
	  _startIndices({data.startIndices.get(), data.rowCount + 1}) {}

ConstraintView::ConstraintView(const ConstraintView &other, ConstraintViewOffset offset)
	: _lowerBounds(other._lowerBounds.subspan(offset.rowOffset, offset.rowSize)),
	  _upperBounds(other._upperBounds.subspan(offset.rowOffset, offset.rowSize)),
	  _varIndices(other._varIndices.subspan(offset.varOffset, offset.varSize)),
	  _varCoefficients(other._varCoefficients.subspan(offset.varOffset, offset.varSize)),
	  _startIndices(other._startIndices.subspan(offset.rowOffset, offset.rowSize)) {}

void ConstraintView::addRowWithLowerBound(double lowerBound) {
	_startIndices[_currentRow] = _currentVariable;
	_lowerBounds[_currentRow] = lowerBound;
	_upperBounds[_currentRow] = kHighsInf;

	_currentRow++;
}

void ConstraintView::addRowWithUpperBound(double upperBound) {
	_startIndices[_currentRow] = _currentVariable;
	_lowerBounds[_currentRow] = -kHighsInf;
	_upperBounds[_currentRow] = upperBound;

	_currentRow++;
}

void ConstraintView::addRow(double lowerBound, double upperBound) {
	_startIndices[_currentRow] = _currentVariable;
	_lowerBounds[_currentRow] = lowerBound;
	_upperBounds[_currentRow] = upperBound;

	_currentRow++;
}

void ConstraintView::addVariable(HighsInt idx, double coefficient) {
	_varIndices[_currentVariable] = idx;
	_varCoefficients[_currentVariable] = coefficient;

	_currentVariable++;
}

} // namespace tt