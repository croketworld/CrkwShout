#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace crkwshout {

/// Writes a text between quotes, as JSON wants it.
std::string jsonText(std::string_view text);

/// Reads the text with that name in a flat JSON object.
std::optional<std::string> readJsonText(std::string_view json, std::string_view name);

} // namespace crkwshout
