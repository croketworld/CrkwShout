#pragma once

#include "crkwshout/IHttpClient.h"

#include <atomic>
#include <memory>

namespace crkwshout {

/// Web client for Linux. It uses the libcurl of the system, looked for when it
/// is needed: without it, the other ways of broadcasting go on working.
class CurlHttpClient final : public IHttpClient {
public:
    CurlHttpClient();
    ~CurlHttpClient() override;

    HttpAnswer send(const HttpRequest& request) override;
    void cancel() noexcept override { isCancelled_.store(true); }

private:
    struct Session;

    std::unique_ptr<Session> session_;
    std::atomic<bool> isCancelled_{false};
};

} // namespace crkwshout
