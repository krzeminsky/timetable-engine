#pragma once

#include <expected>
#include <filesystem>
#include <variant>

class Config {
  private:
	std::filesystem::path _inputPath;
	std::filesystem::path _outputPath;

	Config(int argc, char *argv[]);

  public:
	const std::filesystem::path &inputPath() const;
	const std::filesystem::path &outputPath() const;

	static std::expected<Config, std::string> create(int argc, char *argv[]);
};