#pragma once

#include "highs.h"
#include <memory>
#include <span>
#include <vector>

namespace tt {

struct ConstraintsData {
	std::unique_ptr<double[]> lowerBounds;
	std::unique_ptr<double[]> upperBounds;
	std::unique_ptr<HighsInt[]> varIndices;
	std::unique_ptr<double[]> varCoefficients;
	std::unique_ptr<HighsInt[]> startIndices;

	std::size_t rowCount;
	std::size_t varCount;

	ConstraintsData(std::size_t _rowCount, std::size_t _varCount);
};

struct ConstraintViewOffset {
	std::size_t rowOffset;
	std::size_t rowSize;
	std::size_t varOffset;
	std::size_t varSize;
};

class ConstraintView {
  private:
	std::size_t _currentRow;
	std::size_t _currentVariable;

	std::span<double> _lowerBounds;
	std::span<double> _upperBounds;
	std::span<HighsInt> _varIndices;
	std::span<double> _varCoefficients;
	std::span<HighsInt> _startIndices;

  public:
	ConstraintView(const ConstraintsData &data);
	ConstraintView(const ConstraintView &root, ConstraintViewOffset offset);

	void addRowWithLowerBound(double lowerBound);
	void addRowWithUpperBound(double upperBound);
	void addRow(double lowerBound, double upperBound);

	void addVariable(HighsInt idx, double coefficient);
};

} // namespace tt