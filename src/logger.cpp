#include <iostream>
#include <timetable_engine/logger.hpp>

constexpr std::string_view Logger::getLevelTag(LogLevel level) {
	switch (level) {
	case LogLevel::INFO:
		return "[INFO]";
	case LogLevel::WARN:
		return "[WARN]";
	case LogLevel::ERROR:
		return "[ERROR]";
	case LogLevel::FAIL:
		return "[FAIL]";
	default:
		return "[UNKNOWN]";
	}
}

void Logger::log(LogLevel level, std::string_view message) {
	std::cerr << getLevelTag(level) << " " << message << std::endl;
}

void Logger::info(std::string_view message) {
	log(LogLevel::INFO, message);
}

void Logger::warn(std::string_view message) {
	log(LogLevel::WARN, message);
}

void Logger::error(std::string_view message) {
	log(LogLevel::ERROR, message);
}

void Logger::fail(std::string_view message) {
	log(LogLevel::FAIL, message);
}