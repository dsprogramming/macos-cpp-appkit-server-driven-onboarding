#pragma once

#include <compare>
#include <string>
#include <string_view>

namespace routeready {

struct StepId {
    std::string value;
    bool operator==(const StepId&) const = default;
    auto operator<=>(const StepId&) const = default;
};

struct OptionId {
    std::string value;
    bool operator==(const OptionId&) const = default;
    auto operator<=>(const OptionId&) const = default;
};

/// True when the text matches the ID of the flow format: a lower-case letter, then letters, digits, `_` and `-`, at most 64.
[[nodiscard]] bool is_valid_id(std::string_view value);

}  // namespace routeready
