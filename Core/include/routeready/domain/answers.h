#pragma once

#include <map>
#include <set>
#include <variant>

#include "routeready/domain/decimal.h"
#include "routeready/domain/ids.h"

namespace routeready {

struct OptionAnswer {
    OptionId option;
    bool operator==(const OptionAnswer&) const = default;
};

struct OptionsAnswer {
    std::set<OptionId> options;  // no order: whoever shows or writes them goes through the step
    bool operator==(const OptionsAnswer&) const = default;
};

struct DecimalAnswer {
    Decimal number;
    bool operator==(const DecimalAnswer&) const = default;
};

using Answer = std::variant<OptionAnswer, OptionsAnswer, DecimalAnswer>;
using Answers = std::map<StepId, Answer>;

}  // namespace routeready
