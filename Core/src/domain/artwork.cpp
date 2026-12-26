#include "routeready/domain/artwork.h"

#include <optional>
#include <string_view>

namespace routeready {

namespace {

struct IconName {
    std::string_view name;
    Icon icon;
};

struct PictureName {
    std::string_view name;
    Picture picture;
};

constexpr IconName kIcons[] = {
    {"bag", Icon::bag},         {"bicycle", Icon::bicycle},   {"car", Icon::car},       {"city", Icon::city},
    {"clock", Icon::clock},     {"document", Icon::document}, {"helmet", Icon::helmet}, {"house", Icon::house},
    {"map", Icon::map},         {"mix", Icon::mix},           {"phone", Icon::phone},   {"privacy", Icon::privacy},
    {"scooter", Icon::scooter}, {"sliders", Icon::sliders},   {"vest", Icon::vest},
};

constexpr PictureName kPictures[] = {
    {"welcome", Picture::welcome}, {"parcel", Picture::parcel}, {"town", Picture::town},
    {"clock", Picture::clock},     {"ready", Picture::ready},
};

}  // namespace

std::optional<Icon> icon_from_name(std::string_view name) {
    for (const IconName& candidate : kIcons) {
        if (candidate.name == name) return candidate.icon;
    }
    return std::nullopt;
}

std::optional<Picture> picture_from_name(std::string_view name) {
    for (const PictureName& candidate : kPictures) {
        if (candidate.name == name) return candidate.picture;
    }
    return std::nullopt;
}

}  // namespace routeready
