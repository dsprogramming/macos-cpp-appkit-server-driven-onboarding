#pragma once

#include <compare>
#include <string>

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

}  // namespace routeready
