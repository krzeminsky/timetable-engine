#include <gtest/gtest.h>
#include <timetable_engine/time.hpp>

struct CycleTestCase {
	tt::FBWeekOffset offsetA;
	tt::FBWeekOffset offsetB;
	tt::FBPeriod periodA;
	tt::FBPeriod periodB;
	bool expectedResult;
};

class CycleIntersectionTest : public ::testing::TestWithParam<CycleTestCase> {};

TEST_P(CycleIntersectionTest, ChecksIntersectionCorrectly) {
	const auto &param = GetParam();

	TimeInterval a(0, 0, param.offsetA, param.periodA);
	TimeInterval b(0, 0, param.offsetB, param.periodB);

	EXPECT_EQ(tt::doCyclesIntersect(&a, &b), param.expectedResult);
}

INSTANTIATE_TEST_SUITE_P(
	CycleTests,
	CycleIntersectionTest,
	::testing::Values(
		CycleTestCase{0, 0, 1, 1, true},  // same offsets, same periods
		CycleTestCase{0, 1, 1, 1, true},  // different offsets, same periods
		CycleTestCase{0, 0, 2, 3, true},  // same offsets, different periods
		CycleTestCase{1, 4, 3, 6, true},  // different offsets, different periods, gcd=3, r=3
		CycleTestCase{1, 4, 2, 6, false}, // different offsets, different periods, gcd=2, r=3
		CycleTestCase{0, 1, 2, 2, false}  // swapping weeks
		));