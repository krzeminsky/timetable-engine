#include <gtest/gtest.h>
#include <timetable_engine/model.hpp>
#include <timetable_engine/output_generated.h>
#include <timetable_engine/tests/model_fixture.hpp>

TEST_F(ModelFixture, CorrectlyCalculatesVariableCount) {
	EXPECT_EQ(model->varCount(), 90);
}

TEST_F(ModelFixture, CorrectlyCalculatesUserGroupPairCount) {
	EXPECT_EQ(model->userGroupPairCount(), 30);
}

TEST_F(ModelFixture, ChecksIfUsersAreAssignedToASlotInEachOfTheirGroups) {
	const auto &slots = *payloadPtr->slots();

	std::map<tt::FBID, std::set<tt::FBID>> userAssignedGroups;

	for (const auto resPtr : *outputPtr->result()) {
		auto userId = resPtr->user_id();
		auto slotId = resPtr->slot_id();

		auto groupId = slots.LookupByKey(slotId)->group_id();

		userAssignedGroups[userId].insert(groupId);
	}

	for (const auto user : *payloadPtr->users()) {
		ASSERT_TRUE(userAssignedGroups.contains(user->id()));

		const auto &groups = userAssignedGroups[user->id()];

		for (const auto groupId : *user->group_ids())
			ASSERT_TRUE(groups.contains(groupId));
	}
}

TEST_F(ModelFixture, ChecksIfUsersAreAssignedToASingleSlotInTheSameGroup) {
	const auto &slots = *payloadPtr->slots();

	std::map<tt::FBID, std::set<tt::FBID>> userAssignedGroups;

	for (const auto resPtr : *outputPtr->result()) {
		auto userId = resPtr->user_id();
		auto slotId = resPtr->slot_id();

		auto groupId = slots.LookupByKey(slotId)->group_id();

		ASSERT_FALSE(userAssignedGroups[userId].contains(groupId));
		userAssignedGroups[userId].insert(groupId);
	}
}

// TODO: Test fails
TEST_F(ModelFixture, ChecksIfUsersAreNotAssignedToConflictingSlots) {
	const auto &slotConflictMap = model->slotConflictMap();

	std::map<tt::FBID, std::vector<tt::FBID>> userAssignedSlots;

	for (const auto resPtr : *outputPtr->result())
		userAssignedSlots[resPtr->user_id()].push_back(resPtr->slot_id());

	for (const auto &[userId, slots] : userAssignedSlots) {
		for (std::size_t i = 0; i < slots.size(); i++) {
			for (std::size_t j = i + 1; j < slots.size(); j++) {
				auto key = slots[i] < slots[j] ? slots[i] : slots[j];
				auto val = slots[i] + slots[j] - key;

				if (slotConflictMap.contains(key))
					ASSERT_FALSE(slotConflictMap.at(key).contains(val));
			}
		}
	}
}

// TODO: Test fails
TEST_F(ModelFixture, ChecksIfSlotsAreNotOverfilled) {
	std::map<tt::FBID, int> slotCounter;

	for (const auto resPtr : *outputPtr->result())
		slotCounter[resPtr->slot_id()]++;

	const auto &slots = *payloadPtr->slots();

	for (const auto &[slotId, count] : slotCounter)
		ASSERT_TRUE(count <= slots.LookupByKey(slotId)->capacity());
}