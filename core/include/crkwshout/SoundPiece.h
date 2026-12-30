#pragma once

#include <chrono>
#include <cstdint>
#include <vector>

namespace crkwshout {

/// Some seconds of MP3, cut between two of its frames.
struct SoundPiece {
    std::vector<std::uint8_t> bytes;
    std::chrono::microseconds duration{0};
};

} // namespace crkwshout
