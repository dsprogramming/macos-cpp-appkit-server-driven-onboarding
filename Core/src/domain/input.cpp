#include "routeready/domain/input.h"

#include <optional>

namespace routeready {

std::optional<InputError> problem_with(const Decimal& number, const InputContent& content) {
    if (number.fraction_digits() > content.decimals) return InputError{TooPrecise{content.decimals}};
    if (number < content.minimum || number > content.maximum) {
        return InputError{OutOfRange{content.minimum, content.maximum}};
    }
    return std::nullopt;
}

}  // namespace routeready
