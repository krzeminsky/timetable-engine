#include <numeric>
#include <timetable_engine/refactored/time.hpp>

namespace tt {

bool doCyclesIntersect(const TimeInterval *a, const TimeInterval *b) {
	int offsetA = a->week_offset();
	auto periodA = a->week_period();

	int offsetB = b->week_offset();
	auto periodB = b->week_period();

	// * S1 + C1 * K1 = S2 + C2 * K2
	// * S1, S1 - week offsets
	// * C1, C2 - cycle lengths
	return (std::gcd(periodA, periodB) == 0) ? (offsetA == offsetB) : ((offsetB - offsetA) % std::gcd(periodA, periodB) == 0);
}

} // namespace tt