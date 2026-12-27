#include "routeready/domain/ids.h"

#include <cstddef>
#include <string_view>

namespace routeready {

bool is_valid_id(std::string_view value) {
    if (value.empty() || value.size() > 64) return false;
    if (value.front() < 'a' || value.front() > 'z') return false;
    for (const char character : value.substr(1)) {
        if (character >= 'a' && character <= 'z') continue;
        if (character >= '0' && character <= '9') continue;
        if (character == '_' || character == '-') continue;
        return false;
    }
    return true;
}

}  // namespace routeready
