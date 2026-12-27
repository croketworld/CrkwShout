#pragma once

#include "crkwshout/HttpAnswer.h"
#include "crkwshout/HttpRequest.h"

namespace crkwshout {

/// Asks web servers. One thread sends; any other may cancel.
class IHttpClient {
public:
    virtual ~IHttpClient() = default;

    /// Sends a request and waits for its answer. It does not follow redirections.
    virtual HttpAnswer send(const HttpRequest& request) = 0;

    /// Cuts the request under way and rejects the following ones.
    virtual void cancel() noexcept = 0;
};

} // namespace crkwshout
