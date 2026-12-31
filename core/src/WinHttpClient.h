#pragma once

#include "crkwshout/IHttpClient.h"

#include <memory>
#include <string>

namespace crkwshout {

/// Web client for Windows, with the library, the certificates and the proxy of the system.
class WinHttpClient final : public IHttpClient {
public:
    WinHttpClient();
    ~WinHttpClient() override;

    HttpAnswer send(const HttpRequest& request) override;
    void cancel() noexcept override;

private:
    struct WebCloser {
        void operator()(void* handle) const;
    };
    struct SystemCloser {
        void operator()(void* handle) const;
    };
    using WebHandle = std::unique_ptr<void, WebCloser>;

    void* connectionTo(const std::wstring& host, unsigned short port);

    std::unique_ptr<void, SystemCloser> cancelled_;
    WebHandle session_;
    WebHandle connection_;
    std::wstring host_;
    unsigned short port_ = 0;
};

} // namespace crkwshout
