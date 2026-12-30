#pragma once

#include <chrono>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace crkwshout {

/// Something to ask a web server.
struct HttpRequest {
    std::string method;
    std::string url;
    std::vector<std::string> headers; ///< Each one as "Name: value".
    std::span<const std::uint8_t> body;
    std::chrono::milliseconds timeout{10000};
};

} // namespace crkwshout
