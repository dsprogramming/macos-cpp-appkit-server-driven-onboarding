#pragma once

#include <string_view>

namespace routeready {

/// True when the text has at least one character that is not white space, as the contract's \s defines it.
[[nodiscard]] bool has_non_white_space(std::string_view text);

/// The text without the white space at both ends.
[[nodiscard]] std::string_view trim_white_space(std::string_view text);

}  // namespace routeready
