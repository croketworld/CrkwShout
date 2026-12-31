#pragma once

#include <chrono>

namespace crkwshout {

/// Times of a broadcast through the web. The tests use shorter ones.
struct WebTimes {
    std::chrono::milliseconds piece{4000};     ///< Sound in each piece.
    std::chrono::milliseconds request{10000};  ///< For one request to be answered.
    std::chrono::milliseconds patience{15000}; ///< To get one piece through before giving up.
    std::chrono::milliseconds retry{500};      ///< Before asking again.
    std::chrono::milliseconds close{3000};     ///< To send what is left when the broadcast ends.
};

} // namespace crkwshout
