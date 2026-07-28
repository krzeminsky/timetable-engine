#pragma once

#include "payload_generated.h"
#include <cstdint>

namespace types {

using FBID = std::uint32_t;
using FBOffset = flatbuffers::uoffset_t;

using UserPreferenceVector = flatbuffers::Vector<flatbuffers::Offset<UserPreference>>;
using SlotVector = flatbuffers::Vector<flatbuffers::Offset<Slot>>;
using UserVector = flatbuffers::Vector<flatbuffers::Offset<User>>;
using FBIntVector = flatbuffers::Vector<uint32_t>;

} // namespace types