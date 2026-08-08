#include <ranges>
#include <timetable_engine/refactored/filesystem.hpp>

namespace tt {

bool writeToStream(std::ostream &stream, uint8_t *buffer, std::size_t size) {
	if (!buffer && size > 0)
		return false;

	stream.write(reinterpret_cast<const char *>(buffer), size);

	return static_cast<bool>(stream);
}

std::vector<fs::path> getInputFiles(const fs::path &inputPath) {
	std::vector<fs::path> result;

	for (const auto &entry : fs::directory_iterator(inputPath))
		if (entry.is_regular_file() && entry.file_size() > 0 && entry.path().extension() == TARGET_FILE_EXT)
			result.push_back(entry.path());

	return result;
}

flatbuffers::DetachedBuffer getOutputBuffer(const tt::Model &model, std::span<const double> columns) {
	auto variables = model.getChosenVariables(columns);

	flatbuffers::FlatBufferBuilder builder(64 + (variables.size() * sizeof(Assignment)));

	Assignment *rawAssignments = nullptr;
	auto resultOffset = builder.CreateUninitializedVectorOfStructs<Assignment>(
		variables.size(),
		&rawAssignments);

	for (const auto &&[i, var] : std::views::enumerate(variables))
		rawAssignments[i] = Assignment(var.userId, var.slotId);

	OutputBuilder outputBuilder(builder);
	outputBuilder.add_version(1);
	outputBuilder.add_result(resultOffset);

	auto rootOutput = outputBuilder.Finish();
	builder.Finish(rootOutput);

	return builder.Release();
}

} // namespace tt