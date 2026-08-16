#include <timetable_engine/constraints.hpp>

namespace {

template <typename T>
void printSpan(std::span<T> data) {
	for (const auto item : data) {
		std::cout << item << " ";
	}

	std::cout << std::endl;
}

} // namespace

namespace tt {

ConstraintsData::ConstraintsData(std::size_t _rowCount, std::size_t _varCount)
	: lowerBounds(_rowCount),
	  upperBounds(_rowCount),
	  varIndices(_varCount),
	  varCoefficients(_varCount),
	  startIndices(_rowCount + 1),
	  rowCount(_rowCount),
	  varCount(_varCount) {
	startIndices[_rowCount] = _varCount;
}

ConstraintView::ConstraintView(ConstraintsData &data, ConstraintViewOffset offset)
	: _lowerBounds(std::span<double>(data.lowerBounds.data() + offset.rowOffset, offset.rowSize)),
	  _upperBounds(std::span<double>(data.upperBounds.data() + offset.rowOffset, offset.rowSize)),
	  _varIndices(std::span<HighsInt>(data.varIndices.data() + offset.varOffset, offset.varSize)),
	  _varCoefficients(std::span<double>(data.varCoefficients.data() + offset.varOffset, offset.varSize)),
	  _startIndices(std::span<HighsInt>(data.startIndices.data() + offset.rowOffset, offset.rowSize)),
	  _startOffset(offset.varOffset) {}

void ConstraintView::addRowWithLowerBound(double lowerBound) {
	setRow(_currentRow, _currentVariable, lowerBound, kHighsInf);
	_currentRow++;
}

void ConstraintView::addRowWithUpperBound(double upperBound) {
	setRow(_currentRow, _currentVariable, -kHighsInf, upperBound);
	_currentRow++;
}

void ConstraintView::addRow(double lowerBound, double upperBound) {
	setRow(_currentRow, _currentVariable, lowerBound, upperBound);
	_currentRow++;
}

void ConstraintView::setRow(HighsInt idx, HighsInt rowStart, double lowerBound, double upperBound) {
	_startIndices[idx] = _startOffset + rowStart;
	_lowerBounds[idx] = lowerBound;
	_upperBounds[idx] = upperBound;
}

void ConstraintView::addVariable(HighsInt idx, double coefficient) {
	setVariable(_currentVariable, idx, coefficient);
	_currentVariable++;
}

void ConstraintView::setVariable(HighsInt idx, HighsInt varIdx, double coefficient) {
	_varIndices[idx] = varIdx;
	_varCoefficients[idx] = coefficient;
}

void ConstraintView::debugPrint() const {
	std::cout << "lowerBounds:" << std::endl;
	printSpan<double>(_lowerBounds);

	std::cout << "upperBounds:" << std::endl;
	printSpan<double>(_upperBounds);

	std::cout << "varIndices:" << std::endl;
	printSpan<HighsInt>(_varIndices);

	std::cout << "varCoef" << std::endl;
	printSpan<double>(_varCoefficients);

	std::cout << "startIndices" << std::endl;
	printSpan<HighsInt>(_startIndices);
}

} // namespace tt