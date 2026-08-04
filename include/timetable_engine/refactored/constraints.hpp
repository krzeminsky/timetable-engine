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

	ConstraintsData(std::size_t rowCount, std::size_t varCount);
};

struct ConstraintsDataView {
	std::span<double> lowerBounds;
	std::span<double> upperBounds;
	std::span<HighsInt> varIndices;
	std::span<double> varCoefficients;
	std::span<HighsInt> startIndices;
};

class ConstraintView {
  private:
	ConstraintsDataView _data;

	std::size_t _currentRow;
	std::size_t _currentVariable;

  public:
	ConstraintView(ConstraintsDataView data) : _data(data) {}

	void addRowWithLowerBound(double lowerBound);
	void addRowWithUpperBound(double upperBound);
	void addRow(double lowerBound, double upperBound);

	void addVariable(HighsInt idx, double coefficient);

	const ConstraintsDataView &getView() const { return _data; }
};

} // namespace tt