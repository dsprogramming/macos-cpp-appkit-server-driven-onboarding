#pragma once

// nlohmann/json is third-party code; its warnings are not warnings of this build.
#if defined(__clang__)
#pragma clang system_header
#elif defined(__GNUC__)
#pragma GCC system_header
#endif

#include "../../../ThirdParty/nlohmann/json.hpp"
