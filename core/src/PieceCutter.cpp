#include "crkwshout/PieceCutter.h"

#include <array>

namespace crkwshout {
namespace {

struct Frame {
    std::size_t bytes;
    int samples;
    int hertz;
};

constexpr std::size_t headerBytes = 4;
constexpr std::array version1Kilobits{0, 32, 40, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320};
constexpr std::array version2Kilobits{0, 8, 16, 24, 32, 40, 48, 56, 64, 80, 96, 112, 128, 144, 160};
constexpr std::array version1Hertz{44100, 48000, 32000};

/// Reads the header of an MP3 frame. Nothing if there is none here.
std::optional<Frame> readFrame(std::span<const std::uint8_t> data)
{
    if (data.size() < headerBytes || data[0] != 0xFF || (data[1] & 0xE0) != 0xE0) return std::nullopt;
    const int version = data[1] >> 3 & 3; // 3 is version 1; 2 is version 2; 0 is version 2.5.
    const int layer = data[1] >> 1 & 3;
    const auto bitrate = static_cast<std::size_t>(data[2] >> 4);
    const auto rate = static_cast<std::size_t>(data[2] >> 2 & 3);
    if (version == 1 || layer != 1 || bitrate == 0 || bitrate == 15 || rate == 3) return std::nullopt;

    const bool isFirst = version == 3;
    const int hertz = version1Hertz.at(rate) / (isFirst ? 1 : version == 2 ? 2 : 4);
    const int samples = isFirst ? 1152 : 576;
    const int kilobits = isFirst ? version1Kilobits.at(bitrate) : version2Kilobits.at(bitrate);
    const int padding = data[2] >> 1 & 1;
    return Frame{static_cast<std::size_t>(samples / 8 * kilobits * 1000 / hertz + padding), samples, hertz};
}

} // namespace

PieceCutter::PieceCutter(std::chrono::microseconds length)
    : length_(length)
{
}

void PieceCutter::add(std::span<const std::uint8_t> data)
{
    waiting_.insert(waiting_.end(), data.begin(), data.end());
}

/// Counts one more whole frame, if there is one.
bool PieceCutter::takeFrame()
{
    while (waiting_.size() - counted_ >= headerBytes) {
        const auto frame = readFrame(std::span{waiting_}.subspan(counted_));
        if (!frame) {
            waiting_.erase(waiting_.begin() + static_cast<std::ptrdiff_t>(counted_));
            continue;
        }
        if (waiting_.size() - counted_ < frame->bytes) return false;
        counted_ += frame->bytes;
        duration_ += std::chrono::microseconds{std::int64_t{frame->samples} * 1000000 / frame->hertz};
        return true;
    }
    return false;
}

std::optional<SoundPiece> PieceCutter::next()
{
    while (duration_ < length_) {
        if (!takeFrame()) return std::nullopt;
    }
    return cut();
}

std::optional<SoundPiece> PieceCutter::last()
{
    while (takeFrame()) {
        // Every whole frame goes in it.
    }
    return counted_ == 0 ? std::nullopt : cut();
}

std::optional<SoundPiece> PieceCutter::cut()
{
    const auto end = waiting_.begin() + static_cast<std::ptrdiff_t>(counted_);
    SoundPiece piece{{waiting_.begin(), end}, duration_};
    waiting_.erase(waiting_.begin(), end);
    counted_ = 0;
    duration_ = std::chrono::microseconds{0};
    return piece;
}

} // namespace crkwshout
