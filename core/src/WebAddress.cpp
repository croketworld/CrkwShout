#include "crkwshout/WebAddress.h"

#include "crkwshout/SettingsValidator.h"

namespace crkwshout {

std::string webAddress(std::string_view typed)
{
    auto address = singleLine(typed);
    if (address.find("://") == std::string::npos) address.insert(0, "https://");
    while (address.ends_with('/')) address.pop_back();

    const bool isWeb = address.starts_with("https://") || address.starts_with("http://");
    const auto host = address.find("://") + 3;
    if (!isWeb || host >= address.size() || address[host] == '/' || address.find_first_of(" ?#@\"") != std::string::npos) return {};
    return address + "/api/directo";
}

} // namespace crkwshout
