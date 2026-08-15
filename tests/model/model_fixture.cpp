#include <random>
#include <timetable_engine/tests/model_fixture.hpp>
#include <timetable_engine/types.hpp>

namespace {

class GroupHelper {
  private:
	std::map<tt::FBID, std::unique_ptr<GroupT>> _groups;
	std::vector<std::unique_ptr<SlotT>> _slots;

  public:
	void AddGroup(tt::FBID id) {
		auto group = std::make_unique<GroupT>();
		group->id = id;

		_groups[id] = std::move(group);
	}

	void AddSlot(tt::FBID slotId, tt::FBID groupId, uint32_t capacity, std::vector<TimeInterval> &&intervals) {
		_groups[groupId]->slot_ids.push_back(slotId);

		auto slot = std::make_unique<SlotT>();
		slot->id = slotId;
		slot->group_id = groupId;
		slot->capacity = capacity;
		slot->intervals = std::move(intervals);

		_slots.push_back(std::move(slot));
	}

	std::tuple<std::vector<std::unique_ptr<GroupT>>, std::vector<std::unique_ptr<SlotT>>> build() {
		std::vector<std::unique_ptr<GroupT>> groups;
		groups.reserve(_groups.size());

		for (auto &[gid, g] : _groups)
			groups.push_back(std::move(g));

		return {std::move(groups), std::move(_slots)};
	}
};

tt::FBTime getTime(int day, int hour, int minute) {
	return day * 1440 + hour * 60 + minute;
}

TimeInterval getBasicInterval(int day, int startHour, int startMinute, int endHour, int endMinute) {
	return TimeInterval(getTime(day, startHour, startMinute), getTime(day, endHour, endMinute), 0, 1);
}

} // namespace

void ModelFixture::SetUp() {
	GroupHelper groupHelper;

	groupHelper.AddGroup(0);
	groupHelper.AddGroup(1);
	groupHelper.AddGroup(2);

	// monday
	groupHelper.AddSlot(0, 0, 5, {getBasicInterval(0, 9, 45, 11, 15)});
	groupHelper.AddSlot(1, 1, 5, {getBasicInterval(0, 9, 45, 11, 15)});
	groupHelper.AddSlot(2, 2, 5, {getBasicInterval(0, 13, 10, 14, 45)});

	// tuesday
	groupHelper.AddSlot(3, 2, 5, {getBasicInterval(1, 9, 45, 11, 15)});
	groupHelper.AddSlot(4, 1, 5, {getBasicInterval(1, 13, 10, 14, 45)});
	groupHelper.AddSlot(5, 1, 5, {getBasicInterval(1, 15, 0, 16, 30)});

	// wednesday
	groupHelper.AddSlot(6, 0, 5, {getBasicInterval(2, 9, 45, 11, 15)});
	groupHelper.AddSlot(7, 2, 5, {getBasicInterval(2, 9, 45, 11, 15)});
	groupHelper.AddSlot(8, 0, 5, {getBasicInterval(2, 11, 30, 13, 0)});

	auto [groups, slots] = groupHelper.build();

	std::mt19937_64 gen(2137);
	std::uniform_int_distribution<int> distrib(1, 8);

	std::vector<std::unique_ptr<UserT>> users;
	std::vector<UserPreference> userPrefs;

	for (uint32_t i = 0; i < 10; i++) {
		auto user = std::make_unique<UserT>();
		user->id = i;
		user->group_ids = {0, 1, 2};
		users.push_back(std::move(user));

		for (const auto &slot : slots)
			userPrefs.push_back(UserPreference(i, slot->id, distrib(gen)));
	}

	PayloadT payload;
	payload.version = 1;
	payload.slots = std::move(slots);
	payload.users = std::move(users);
	payload.user_preferences = std::move(userPrefs);
	payload.groups = std::move(groups);

	flatbuffers::FlatBufferBuilder builder;
	auto offset = Payload::Pack(builder, &payload);
	builder.Finish(offset);

	// class members
	payloadBuffer = builder.Release();
	payloadPtr = GetPayload(payloadBuffer.data());

	model = std::make_unique<tt::Model>(*payloadPtr);

	std::cout << "Elo zelo" << std::endl;

	outputBuffer = model->run();

	std::cout << "Elo zelo" << std::endl;

	outputPtr = GetOutput(outputBuffer.data());

	std::cout << "Elo zelo" << std::endl;
}