#pragma once

#include "highs.h"
#include <memory>
#include <span>
#include <vector>

namespace tt {

struct ConstraintsData {
	std::vector<double> lowerBounds;
	std::vector<double> upperBounds;
	std::vector<HighsInt> varIndices;
	std::vector<double> varCoefficients;
	std::vector<HighsInt> startIndices;

	std::size_t rowCount = 0;
	std::size_t varCount = 0;

	ConstraintsData(std::size_t _rowCount, std::size_t _varCount);
};

struct ConstraintViewOffset {
	std::size_t rowOffset = 0;
	std::size_t rowSize = 0;
	std::size_t varOffset = 0;
	std::size_t varSize = 0;
};

class ConstraintView {
  private:
	std::size_t _currentRow = 0;
	std::size_t _currentVariable = 0;

	std::size_t _startOffset = 0;

	std::span<double> _lowerBounds;
	std::span<double> _upperBounds;
	std::span<HighsInt> _varIndices;
	std::span<double> _varCoefficients;
	std::span<HighsInt> _startIndices;

  public:
	ConstraintView(ConstraintsData &root, ConstraintViewOffset offset);

	void addRowWithLowerBound(double lowerBound);
	void addRowWithUpperBound(double upperBound);
	void addRow(double lowerBound, double upperBound);

	void setRow(HighsInt idx, HighsInt rowStart, double lowerBound, double upperBound);

	void addVariable(HighsInt idx, double coefficient);

	void setVariable(HighsInt idx, HighsInt varIdx, double coefficient);

	void debugPrint() const;
};

} // namespace tt