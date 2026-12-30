#pragma once

#include <string>

namespace crkwshout {

/// What a web server answered.
struct HttpAnswer {
    int status = 0; ///< 0 if there was no answer.
    std::string body;
};

} // namespace crkwshout
