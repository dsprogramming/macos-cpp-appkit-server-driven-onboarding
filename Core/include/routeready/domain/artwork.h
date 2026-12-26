#pragma once

#include <optional>
#include <string_view>

namespace routeready {

enum class Icon { bag, bicycle, car, city, clock, document, helmet, house, map, mix, phone, privacy, scooter, sliders, vest };
enum class Picture { welcome, parcel, town, clock, ready };

/// The icon of the contract vocabulary with this name, or nothing.
[[nodiscard]] std::optional<Icon> icon_from_name(std::string_view name);

/// The picture of the contract vocabulary with this name, or nothing.
[[nodiscard]] std::optional<Picture> picture_from_name(std::string_view name);

}  // namespace routeready
