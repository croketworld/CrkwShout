#pragma once

#include "crkwshout/SoundPiece.h"

#include <chrono>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace crkwshout {

/// Cuts an MP3 stream into pieces of the same length.
class PieceCutter {
public:
    explicit PieceCutter(std::chrono::microseconds length);

    /// Takes the next bytes of the stream.
    void add(std::span<const std::uint8_t> data);

    /// Returns the next piece if it is complete.
    std::optional<SoundPiece> next();

    /// Returns what is left, although it is shorter. Nothing if there is no whole frame.
    std::optional<SoundPiece> last();

private:
    bool takeFrame();
    std::optional<SoundPiece> cut();

    std::chrono::microseconds length_;
    std::vector<std::uint8_t> waiting_;
    std::size_t counted_ = 0; ///< Bytes of whole frames at the start of what is waiting.
    std::chrono::microseconds duration_{0};
};

} // namespace crkwshout
