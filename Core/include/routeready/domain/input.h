#pragma once

#include <cstddef>
#include <variant>

#include "routeready/domain/decimal.h"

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

}  // namespace routeready
