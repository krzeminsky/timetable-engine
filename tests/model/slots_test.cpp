#include <gtest/gtest.h>
#include <timetable_engine/model.hpp>
#include <timetable_engine/tests/model_fixture.hpp>

TEST_F(ModelFixture, CorrectlyChecksOverlapingSlotConflicts) {
	auto slotConflictMap = model->slotConflictMap();

	EXPECT_EQ(slotConflictMap.size(), 2);

	ASSERT_TRUE(slotConflictMap.contains(0));
	EXPECT_TRUE(slotConflictMap.at(0).contains(1));

	ASSERT_TRUE(slotConflictMap.contains(6));
	EXPECT_TRUE(slotConflictMap.at(6).contains(7));
}