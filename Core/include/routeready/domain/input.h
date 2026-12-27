#pragma once

#include <cstddef>
#include <expected>
#include <optional>
#include <string_view>
#include <variant>

#include "routeready/domain/decimal.h"
#include "routeready/domain/flow.h"

namespace routeready {

struct Empty {
    bool operator==(const Empty&) const = default;
};

struct NotANumber {
    bool operator==(const NotANumber&) const = default;
};

struct OutOfRange {
    Decimal minimum, maximum;
    bool operator==(const OutOfRange&) const = default;
};

struct TooPrecise {
    std::size_t decimals;
    bool operator==(const TooPrecise&) const = default;
};

using InputError = std::variant<Empty, NotANumber, OutOfRange, TooPrecise>;

/// Precision and limits: steps 3 and 4 below; continue_in asks the same question about an earlier answer.
[[nodiscard]] std::optional<InputError> problem_with(const Decimal& number, const InputContent& content);

[[nodiscard]] std::expected<Decimal, InputError> parse_input(std::string_view text, const InputContent& content);

}  // namespace routeready
