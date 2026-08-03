#pragma once

#include "highs.h"
#include <span>
#include <vector>

namespace tt {

struct ConstraintsData {
	std::vector<double> lowerBounds;
	std::vector<double> upperBounds;
	std::vector<HighsInt> varIndices;
	std::vector<double> varCoefficients;
	std::vector<HighsInt> startIndices;

	ConstraintsData(std::size_t rowCount, std::size_t varCount);
};

struct ConstraintViewOffset {
	std::size_t rowOffset;
	std::size_t rowCount;
	std::size_t varOffset;
	std::size_t varCount;
};

class ConstraintView {
  private:
	std::span<double> _lowerBounds;
	std::span<double> _upperBounds;
	std::span<HighsInt> _varIndices;
	std::span<double> _varCoefficients;
	std::span<HighsInt> _startIndices;

	std::size_t _currentRow;
	std::size_t _currentVariable;

  public:
	ConstraintView(const ConstraintsData &data, ConstraintViewOffset offset);

	void addRowWithUpperBound(double upperBound);
	void addRowWithLowerBound(double lowerBound);
	void addRow(double lowerBound, double upperBound);
	void addRow();

	void setLowerBound(double lowerBound);
	void setUpperBound(double upperBound);

	void addVariable(HighsInt idx, double coefficient);
	void addVariable(HighsInt idx);

	void setCoefficients(double coefficient);
};

} // namespace tt