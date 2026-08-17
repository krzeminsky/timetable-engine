#include <argparse/argparse.hpp>
#include <timetable_engine/config.hpp>

Config::Config(int argc, char *argv[]) {
	argparse::ArgumentParser program("timetable-engine", "1.0.0");

	program.add_argument("input")
		.help("Input directory path.")
		.action([](const std::string &value) {
			std::filesystem::path path = value;

			if (!std::filesystem::is_directory(path)) {
				throw std::runtime_error("Passed input directory path does not point to a valid directory.");
			}

			return path;
		});

	program.add_argument("-o", "--output")
		.help("Output directory path. If the directory doesn't exist, it will be created.")
		.default_value(std::filesystem::path("./"))
		.action([](const std::string &value) {
			return std::filesystem::path(value);
		});

	program.parse_args(argc, argv);

	this->_inputPath = program.get<std::filesystem::path>("input");
	this->_outputPath = program.get<std::filesystem::path>("--output");
}

const std::filesystem::path &Config::inputPath() const {
	return this->_inputPath;
}

const std::filesystem::path &Config::outputPath() const {
	return this->_outputPath;
}

std::expected<Config, std::string> Config::create(int argc, char *argv[]) {
	try {
		return Config(argc, argv);
	} catch (const std::exception &ex) {
		return std::unexpected(ex.what());
	}
}