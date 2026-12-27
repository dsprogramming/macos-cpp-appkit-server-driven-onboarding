#include "routeready/domain/input.h"

#include <algorithm>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include "domain/text.h"

namespace routeready {

std::optional<InputError> problem_with(const Decimal& number, const InputContent& content) {
    if (number.fraction_digits() > content.decimals) return InputError{TooPrecise{content.decimals}};
    if (number < content.minimum || number > content.maximum) {
        return InputError{OutOfRange{content.minimum, content.maximum}};
    }
    return std::nullopt;
}

std::expected<Decimal, InputError> parse_input(std::string_view text, const InputContent& content) {
    const std::string_view trimmed = trim_white_space(text);
    if (trimmed.empty()) return std::unexpected(InputError{Empty{}});

    std::string normalized(trimmed);
    std::replace(normalized.begin(), normalized.end(), ',', '.');
    const std::optional<Decimal> number = Decimal::parse(normalized);
    if (!number) return std::unexpected(InputError{NotANumber{}});

    if (std::optional<InputError> problem = problem_with(*number, content)) {
        return std::unexpected(std::move(*problem));
    }
    return *number;
}

}  // namespace routeready
