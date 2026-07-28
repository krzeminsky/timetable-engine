/*
#include <timetable_engine/model.hpp>

namespace model {

size_t ModelVariables::findIdx(uint32_t userId, uint32_t slotId) const {
	auto elCount = this->_indices.size();
	auto &vec = this->_indices;

	size_t low = 0;
	size_t high = elCount;

	size_t firstMatch = elCount;

	while (low < high) {
		size_t mid = low + (high - low) / 2;

		if (vec[mid].userId < userId)
			low = mid + 1;
		else if (userId < vec[mid].userId)
			high = mid;
		else {
			firstMatch = mid;
			break;
		}
	}

	if (firstMatch == elCount)
		return elCount;

	for (size_t i = firstMatch; i < elCount && vec[i].userId == userId; i++)
		if (vec[i].slotId == slotId)
			return i;

	for (size_t i = firstMatch; i > 0 && vec[i].userId == userId; i--)
		if (vec[i].slotId == slotId)
			return i;

	if (vec[0].slotId == slotId)
		return 0;

	return elCount;
}

void ModelVariables::add(uint32_t userId, uint32_t slotId) { _indices.push_back({userId, slotId}); }

const MatrixIdx &ModelVariables::get(size_t idx) const { return this->_indices[idx]; }

size_t ModelVariables::size() const { return this->_indices.size(); }

void ModelVariables::shrink() { this->_indices.shrink_to_fit(); }

} // namespace model
 */