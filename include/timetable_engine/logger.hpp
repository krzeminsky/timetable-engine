#pragma once

#include <string_view>

enum class LogLevel {
	INFO,
	WARN,
	ERROR,
	FAIL
};

class Logger {
  private:
	static constexpr std::string_view getLevelTag(LogLevel level);
	static void log(LogLevel level, std::string_view message);

  public:
	static void info(std::string_view message);
	static void warn(std::string_view message);
	static void error(std::string_view message);
	static void fail(std::string_view message);
};