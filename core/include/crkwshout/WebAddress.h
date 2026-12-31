#pragma once

#include <string>
#include <string_view>

namespace crkwshout {

/// Returns the address that receives broadcasts in the web the user typed.
/// Without "http://" it is a safe address. It is empty if it is not an address.
std::string webAddress(std::string_view typed);

} // namespace crkwshout
