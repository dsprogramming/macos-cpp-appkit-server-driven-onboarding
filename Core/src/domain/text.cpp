#include "text.h"

#include <cstddef>
#include <string_view>

namespace routeready {

namespace {

// The \s of ECMA-262, which the contract's \S uses.
constexpr std::string_view kWhitespace[] = {
    "\x09",         "\x0A",         "\x0B",         "\x0C",         "\x0D",         "\x20",         "\xC2\xA0",
    "\xE1\x9A\x80", "\xE2\x80\x80", "\xE2\x80\x81", "\xE2\x80\x82", "\xE2\x80\x83", "\xE2\x80\x84", "\xE2\x80\x85",
    "\xE2\x80\x86", "\xE2\x80\x87", "\xE2\x80\x88", "\xE2\x80\x89", "\xE2\x80\x8A", "\xE2\x80\xA8", "\xE2\x80\xA9",
    "\xE2\x80\xAF", "\xE2\x81\x9F", "\xE3\x80\x80", "\xEF\xBB\xBF",
};

std::size_t white_space_length(std::string_view text, std::size_t index) {
    const std::string_view rest = text.substr(index);
    for (const std::string_view white_space : kWhitespace) {
        if (rest.starts_with(white_space)) return white_space.size();
    }
    return 0;
}

}  // namespace

bool has_non_white_space(std::string_view text) {
    for (std::size_t index = 0; index < text.size();) {
        const std::size_t length = white_space_length(text, index);
        if (length == 0) return true;
        index += length;
    }
    return false;
}

std::string_view trim_white_space(std::string_view text) {
    std::size_t start = 0;
    while (start < text.size()) {
        const std::size_t length = white_space_length(text, start);
        if (length == 0) break;
        start += length;
    }

    std::size_t last = start;
    for (std::size_t index = start; index < text.size();) {
        const std::size_t length = white_space_length(text, index);
        if (length == 0) {
            ++index;
            last = index;
        } else {
            index += length;
        }
    }
    return text.substr(start, last - start);
}

}  // namespace routeready
