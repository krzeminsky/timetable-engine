#include <gtest/gtest.h>
#include <timetable_engine/model.hpp>
#include <timetable_engine/tests/model_fixture.hpp>

TEST_F(ModelFixture, CorrectlyReturnsVarIdx) {
	EXPECT_EQ(model->getVarIdx(1, 1), 12);
	EXPECT_EQ(model->getVarIdx(5, 3), 52);
	EXPECT_EQ(model->getVarIdx(7, 0), 63);
}

TEST_F(ModelFixture, CorrectlySelectsChosenVariables) {
	std::vector<double> columns(90);
	columns[12] = 1;
	columns[52] = 1;
	columns[63] = 1;

	auto res = model->getChosenVariables(columns);
	ASSERT_EQ(res.size(), 3);

	EXPECT_EQ(res[0].userId, 1);
	EXPECT_EQ(res[0].slotId, 1);

	EXPECT_EQ(res[1].userId, 5);
	EXPECT_EQ(res[1].slotId, 3);

	EXPECT_EQ(res[2].userId, 7);
	EXPECT_EQ(res[2].slotId, 0);
}