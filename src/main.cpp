#include <iostream>
#include <timetable_engine/config.hpp>
#include <timetable_engine/logger.hpp>

int main(int argc, char *argv[]) {
	auto config = Config::create(argc, argv);
	if (!config.has_value()) {
		Logger::fail("Failed to parse command: " + config.error());
		return 1;
	}

	return 0;
}
