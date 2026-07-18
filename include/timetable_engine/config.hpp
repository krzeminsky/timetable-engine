#pragma once

#include <expected>
#include <filesystem>
#include <variant>

namespace fs = std::filesystem;

class Config {
  private:
	fs::path _inputPath;
	fs::path _outputPath;

	Config(int argc, char *argv[]);

  public:
	const fs::path &inputPath() const;
	const fs::path &outputPath() const;

	static std::expected<Config, std::string> create(int argc, char *argv[]);
};