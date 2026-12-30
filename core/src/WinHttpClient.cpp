#include "WinHttpClient.h"

#include <windows.h>

#include <winhttp.h>

#include <array>
#include <atomic>
#include <chrono>
#include <memory>
#include <span>
#include <vector>

namespace crkwshout {
namespace {

constexpr std::size_t mostAnswerBytes = 64 * 1024;

std::wstring wide(std::string_view text)
{
    const int size = MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0);
    std::wstring result(static_cast<std::size_t>(size), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), result.data(), size);
    return result;
}

std::wstring allHeaders(const HttpRequest& request)
{
    std::wstring all;
    for (const auto& header : request.headers) all.append(wide(header)).append(L"\r\n");
    return all;
}

int statusOf(HINTERNET request)
{
    DWORD status = 0;
    DWORD size = sizeof status;
    const bool isRead = WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX,
        &status, &size, WINHTTP_NO_HEADER_INDEX);
    return isRead ? static_cast<int>(status) : 0;
}

struct EventCloser {
    void operator()(void* event) const { CloseHandle(event); }
};
using Event = std::unique_ptr<void, EventCloser>;

Event makeEvent()
{
    return Event{CreateEventW(nullptr, TRUE, FALSE, nullptr)};
}

/// What WinHTTP uses while a request is under way.
struct Progress {
    std::vector<std::uint8_t> body;
    std::array<char, 4096> data{};
    Event done = makeEvent();
    Event closed = makeEvent();
    std::atomic<bool> isGood{false};
    std::atomic<std::size_t> read{0};
};

/// A request under way. WinHTTP works on its own and tells how it goes from a
/// thread of its own: that way a wait can end at any moment.
class Exchange {
public:
    using Clock = std::chrono::steady_clock;

    Exchange(HINTERNET request, HANDLE cancelled, std::chrono::milliseconds timeout, std::span<const std::uint8_t> body)
        : request_(request)
        , cancelled_(cancelled)
        , limit_(Clock::now() + timeout)
    {
        progress_->body.assign(body.begin(), body.end());
        // WinHTTP has its own share, and gives it up when it has nothing else to say.
        auto share = std::make_unique<Share>(progress_);
        auto* context = share.get();
        isWatched_ = progress_->done && progress_->closed && WinHttpSetOption(request_, WINHTTP_OPTION_CONTEXT_VALUE, static_cast<void*>(&context), sizeof context)
            && WinHttpSetStatusCallback(request_, &Exchange::listen, WINHTTP_CALLBACK_FLAG_ALL_COMPLETIONS | WINHTTP_CALLBACK_FLAG_HANDLES, 0)
                != WINHTTP_INVALID_STATUS_CALLBACK;
        if (isWatched_) context_ = share.release();
    }

    Exchange(const Exchange&) = delete;
    Exchange& operator=(const Exchange&) = delete;

    ~Exchange()
    {
        constexpr DWORD farewell = 2000;
        WinHttpCloseHandle(request_);
        if (isWatched_) WaitForSingleObject(progress_->closed.get(), farewell);
    }

    /// Sends the request with its body.
    bool ask(const std::wstring& headers)
    {
        auto& body = progress_->body;
        const auto size = static_cast<DWORD>(body.size());
        return finish([&] {
            return WinHttpSendRequest(request_, headers.c_str(), static_cast<DWORD>(headers.size()), size == 0 ? WINHTTP_NO_REQUEST_DATA : body.data(),
                size, size, reinterpret_cast<DWORD_PTR>(context_));
        });
    }

    /// Waits for the answer to begin.
    bool listenTo()
    {
        return finish([&] { return WinHttpReceiveResponse(request_, nullptr); });
    }

    bool readBody(std::string& body)
    {
        auto& data = progress_->data;
        while (finish([&] { return WinHttpReadData(request_, data.data(), static_cast<DWORD>(data.size()), nullptr); })) {
            const auto size = progress_->read.load();
            if (size == 0) return true;
            if (body.size() + size > mostAnswerBytes) return false;
            body.append(data.data(), size);
        }
        return false;
    }

private:
    using Share = std::shared_ptr<Progress>;

    /// Begins one step and waits for it. False if it fails, takes too long or is cancelled.
    template <typename Step>
    bool finish(Step begin)
    {
        if (!isWatched_) return false;
        ResetEvent(progress_->done.get());
        if (!begin()) return false;
        const auto left = std::chrono::duration_cast<std::chrono::milliseconds>(limit_ - Clock::now()).count();
        const std::array<HANDLE, 2> events{cancelled_, progress_->done.get()};
        const auto first = WaitForMultipleObjects(2, events.data(), FALSE, left > 0 ? static_cast<DWORD>(left) : 0);
        return first == WAIT_OBJECT_0 + 1 && progress_->isGood.load();
    }

    static void CALLBACK listen(HINTERNET, DWORD_PTR context, DWORD status, void*, DWORD length)
    {
        auto* share = reinterpret_cast<Share*>(context);
        if (!share) return;
        auto& progress = **share;
        switch (status) {
        case WINHTTP_CALLBACK_STATUS_READ_COMPLETE: progress.read.store(length); [[fallthrough]];
        case WINHTTP_CALLBACK_STATUS_SENDREQUEST_COMPLETE:
        case WINHTTP_CALLBACK_STATUS_HEADERS_AVAILABLE:
            progress.isGood.store(true);
            SetEvent(progress.done.get());
            break;
        case WINHTTP_CALLBACK_STATUS_REQUEST_ERROR:
            progress.isGood.store(false);
            SetEvent(progress.done.get());
            break;
        case WINHTTP_CALLBACK_STATUS_HANDLE_CLOSING:
            SetEvent(progress.closed.get());
            delete share;
            break;
        default: break;
        }
    }

    HINTERNET request_;
    HANDLE cancelled_;
    Clock::time_point limit_;
    Share progress_ = std::make_shared<Progress>();
    Share* context_ = nullptr;
    bool isWatched_ = false;
};

} // namespace

void WinHttpClient::WebCloser::operator()(void* handle) const
{
    WinHttpCloseHandle(handle);
}

void WinHttpClient::SystemCloser::operator()(void* handle) const
{
    CloseHandle(handle);
}

WinHttpClient::WinHttpClient()
    : cancelled_(CreateEventW(nullptr, TRUE, FALSE, nullptr))
    , session_(WinHttpOpen(L"CrkwShout", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, WINHTTP_FLAG_ASYNC))
{
}

WinHttpClient::~WinHttpClient() = default;

/// The connection is kept while the server is the same.
void* WinHttpClient::connectionTo(const std::wstring& host, unsigned short port)
{
    if (!connection_ || host != host_ || port != port_) {
        connection_.reset(WinHttpConnect(session_.get(), host.c_str(), port, 0));
        host_ = host;
        port_ = port;
    }
    return connection_.get();
}

HttpAnswer WinHttpClient::send(const HttpRequest& request)
{
    HttpAnswer answer;
    const auto url = wide(request.url);
    URL_COMPONENTS parts{};
    parts.dwStructSize = sizeof parts;
    parts.dwHostNameLength = parts.dwUrlPathLength = parts.dwExtraInfoLength = static_cast<DWORD>(-1);
    if (!cancelled_ || !session_ || !WinHttpCrackUrl(url.c_str(), 0, 0, &parts)) return answer;

    auto* connection = connectionTo({parts.lpszHostName, parts.dwHostNameLength}, parts.nPort);
    if (!connection) return answer;
    // The query follows the path in the same text, already written as it has to be sent.
    const std::wstring path(parts.lpszUrlPath, static_cast<std::size_t>(parts.dwUrlPathLength) + parts.dwExtraInfoLength);
    const DWORD flags = WINHTTP_FLAG_ESCAPE_DISABLE | WINHTTP_FLAG_ESCAPE_DISABLE_QUERY
        | (parts.nScheme == INTERNET_SCHEME_HTTPS ? static_cast<DWORD>(WINHTTP_FLAG_SECURE) : 0U);
    auto* handle = WinHttpOpenRequest(connection, wide(request.method).c_str(), path.c_str(), nullptr, WINHTTP_NO_REFERER,
        WINHTTP_DEFAULT_ACCEPT_TYPES, flags);
    if (!handle) return answer;

    Exchange exchange(handle, cancelled_.get(), request.timeout, request.body);
    const int timeout = static_cast<int>(request.timeout.count());
    WinHttpSetTimeouts(handle, timeout, timeout, timeout, timeout);
    DWORD stay = WINHTTP_OPTION_REDIRECT_POLICY_NEVER;
    WinHttpSetOption(handle, WINHTTP_OPTION_REDIRECT_POLICY, &stay, sizeof stay);
    if (exchange.ask(allHeaders(request)) && exchange.listenTo() && exchange.readBody(answer.body)) answer.status = statusOf(handle);
    return answer;
}

void WinHttpClient::cancel() noexcept
{
    if (cancelled_) SetEvent(cancelled_.get());
}

} // namespace crkwshout
