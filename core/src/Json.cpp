#include "Json.h"

#include <charconv>

namespace crkwshout {
namespace {

/// Adds a character of the basic plane, in UTF-8.
void append(std::string& text, unsigned int code)
{
    if (code < 0x80) {
        text.push_back(static_cast<char>(code));
    } else if (code < 0x800) {
        text.push_back(static_cast<char>(0xC0 | code >> 6));
        text.push_back(static_cast<char>(0x80 | (code & 0x3F)));
    } else {
        text.push_back(static_cast<char>(0xE0 | code >> 12));
        text.push_back(static_cast<char>(0x80 | (code >> 6 & 0x3F)));
        text.push_back(static_cast<char>(0x80 | (code & 0x3F)));
    }
}

} // namespace

std::string jsonText(std::string_view text)
{
    std::string result{"\""};
    for (const char c : text) {
        if (static_cast<unsigned char>(c) < 0x20) continue;
        if (c == '"' || c == '\\') result.push_back('\\');
        result.push_back(c);
    }
    result.push_back('"');
    return result;
}

std::optional<std::string> readJsonText(std::string_view json, std::string_view name)
{
    const auto label = jsonText(name) + ":\"";
    const auto place = json.find(label);
    if (place == std::string_view::npos) return std::nullopt;

    std::string text;
    for (auto at = place + label.size(); at < json.size(); ++at) {
        if (json[at] == '"') return text;
        if (json[at] != '\\') {
            text.push_back(json[at]);
            continue;
        }
        if (++at >= json.size()) return std::nullopt;
        if (json[at] != 'u') {
            text.push_back(json[at]);
            continue;
        }
        if (at + 4 >= json.size()) return std::nullopt;
        unsigned int code = 0;
        const auto* first = json.data() + at + 1;
        if (std::from_chars(first, first + 4, code, 16).ptr != first + 4) return std::nullopt;
        append(text, code);
        at += 4;
    }
    return std::nullopt;
}

} // namespace crkwshout
