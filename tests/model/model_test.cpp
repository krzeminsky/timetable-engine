#include <gtest/gtest.h>
#include <timetable_engine/model.hpp>
#include <timetable_engine/tests/model_fixture.hpp>

TEST_F(ModelFixture, CorrectlyCalculatesVariableCount) {
	EXPECT_EQ(model->varCount(), 90);
}

TEST_F(ModelFixture, CorrectlyCalculatesUserGroupPairCount) {
	EXPECT_EQ(model->userGroupPairCount(), 30);
}