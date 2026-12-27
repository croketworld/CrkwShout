#include "crkwshout/HttpClientFactory.h"

#ifdef _WIN32
#include "WinHttpClient.h"
#else
#include "CurlHttpClient.h"
#endif

namespace crkwshout {

std::unique_ptr<IHttpClient> createHttpClient()
{
#ifdef _WIN32
    return std::make_unique<WinHttpClient>();
#else
    return std::make_unique<CurlHttpClient>();
#endif
}

} // namespace crkwshout
