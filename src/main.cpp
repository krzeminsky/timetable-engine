#include <iostream>
#include <timetable_engine/config.hpp>

int main(int argc, char *argv[]) {
	auto config = Config::create(argc, argv);
	if (!config.has_value()) {
		std::cerr << "Failed to parse command: " << config.error() << std::endl;
		return 1;
	}

	return 0;
}
