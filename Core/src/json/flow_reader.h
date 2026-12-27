#pragma once

#include <expected>
#include <string_view>

#include "routeready/domain/flow.h"

namespace routeready {

[[nodiscard]] std::expected<Flow, FlowError> read_flow(std::string_view text);

}  // namespace routeready
