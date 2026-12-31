#include "CurlHttpClient.h"

#include <curl/curl.h>
#include <dlfcn.h>

#include <algorithm>
#include <utility>

namespace crkwshout {
namespace {

constexpr std::size_t mostAnswerBytes = 64 * 1024;

/// The functions of libcurl that are used.
class CurlLibrary {
public:
    static const CurlLibrary& shared()
    {
        // It stays loaded: libcurl does not like to be started again and again.
        static const CurlLibrary library;
        return library;
    }

    [[nodiscard]] bool isReady() const { return isReady_; }

    decltype(&curl_easy_init) init = nullptr;
    decltype(&curl_easy_cleanup) cleanup = nullptr;
    decltype(&curl_easy_reset) reset = nullptr;
    decltype(&curl_easy_setopt) setOption = nullptr;
    decltype(&curl_easy_perform) perform = nullptr;
    decltype(&curl_easy_getinfo) getInfo = nullptr;
    decltype(&curl_slist_append) append = nullptr;
    decltype(&curl_slist_free_all) freeList = nullptr;

private:
    CurlLibrary()
    {
        for (const char* name : {"libcurl.so.4", "libcurl-gnutls.so.4"}) {
            if (!library_) library_ = dlopen(name, RTLD_NOW | RTLD_LOCAL);
        }
        isReady_ = library_ && find(init, "curl_easy_init") && find(cleanup, "curl_easy_cleanup") && find(reset, "curl_easy_reset")
            && find(setOption, "curl_easy_setopt") && find(perform, "curl_easy_perform") && find(getInfo, "curl_easy_getinfo")
            && find(append, "curl_slist_append") && find(freeList, "curl_slist_free_all");
    }

    template <typename Function>
    bool find(Function& function, const char* name)
    {
        function = reinterpret_cast<Function>(dlsym(library_, name));
        return function != nullptr;
    }

    void* library_ = nullptr;
    bool isReady_ = false;
};

struct Reading {
    std::span<const std::uint8_t> left;
};

std::size_t give(char* target, std::size_t size, std::size_t count, void* data)
{
    auto& reading = *static_cast<Reading*>(data);
    const auto bytes = std::min(size * count, reading.left.size());
    std::copy_n(reading.left.begin(), bytes, target);
    reading.left = reading.left.subspan(bytes);
    return bytes;
}

std::size_t take(char* source, std::size_t size, std::size_t count, void* data)
{
    auto& body = *static_cast<std::string*>(data);
    if (body.size() + size * count > mostAnswerBytes) return 0;
    body.append(source, size * count);
    return size * count;
}

int goesOn(void* cancelled, curl_off_t, curl_off_t, curl_off_t, curl_off_t)
{
    return static_cast<const std::atomic<bool>*>(cancelled)->load() ? 1 : 0;
}

} // namespace

/// The session keeps the connection open between requests.
struct CurlHttpClient::Session {
    const CurlLibrary& library = CurlLibrary::shared();
    CURL* curl = library.isReady() ? library.init() : nullptr;

    Session() = default;
    Session(const Session&) = delete;
    Session& operator=(const Session&) = delete;
    ~Session()
    {
        if (curl) library.cleanup(curl);
    }
};

CurlHttpClient::CurlHttpClient()
    : session_(std::make_unique<Session>())
{
}

CurlHttpClient::~CurlHttpClient() = default;

HttpAnswer CurlHttpClient::send(const HttpRequest& request)
{
    HttpAnswer answer;
    if (!session_->curl || isCancelled_.load()) return answer;

    const auto& library = session_->library;
    auto* curl = session_->curl;
    library.reset(curl);
    Reading reading{request.body};
    curl_slist* headers = library.append(nullptr, "Expect:"); // Without waiting for permission to send the body.
    for (const auto& header : request.headers) headers = library.append(headers, header.c_str());

    library.setOption(curl, CURLOPT_URL, request.url.c_str());
    library.setOption(curl, CURLOPT_PROTOCOLS_STR, "http,https");
    library.setOption(curl, CURLOPT_USERAGENT, "CrkwShout");
    library.setOption(curl, CURLOPT_HTTPHEADER, headers);
    library.setOption(curl, CURLOPT_UPLOAD, 1L);
    library.setOption(curl, CURLOPT_CUSTOMREQUEST, request.method.c_str());
    library.setOption(curl, CURLOPT_INFILESIZE_LARGE, static_cast<curl_off_t>(request.body.size()));
    library.setOption(curl, CURLOPT_READFUNCTION, &give);
    library.setOption(curl, CURLOPT_READDATA, &reading);
    library.setOption(curl, CURLOPT_WRITEFUNCTION, &take);
    library.setOption(curl, CURLOPT_WRITEDATA, &answer.body);
    library.setOption(curl, CURLOPT_NOPROGRESS, 0L);
    library.setOption(curl, CURLOPT_XFERINFOFUNCTION, &goesOn);
    library.setOption(curl, CURLOPT_XFERINFODATA, &isCancelled_);
    library.setOption(curl, CURLOPT_NOSIGNAL, 1L);
    library.setOption(curl, CURLOPT_TIMEOUT_MS, static_cast<long>(request.timeout.count()));

    long status = 0;
    if (library.perform(curl) == CURLE_OK) library.getInfo(curl, CURLINFO_RESPONSE_CODE, &status);
    library.freeList(headers);
    answer.status = static_cast<int>(status);
    return answer;
}

} // namespace crkwshout
