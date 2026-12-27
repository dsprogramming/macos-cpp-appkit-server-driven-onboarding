#include <routeready/domain/artwork.h>

#include <optional>
#include <string_view>

#include <gtest/gtest.h>

namespace {

struct IconName {
    std::string_view name;
    routeready::Icon icon;
};

struct PictureName {
    std::string_view name;
    routeready::Picture picture;
};

}  // namespace

TEST(Artwork, ReadsEveryIconName) {
    const IconName icons[] = {
        {"bag", routeready::Icon::bag},         {"bicycle", routeready::Icon::bicycle}, {"car", routeready::Icon::car},
        {"city", routeready::Icon::city},       {"clock", routeready::Icon::clock},     {"document", routeready::Icon::document},
        {"helmet", routeready::Icon::helmet},   {"house", routeready::Icon::house},     {"map", routeready::Icon::map},
        {"mix", routeready::Icon::mix},         {"phone", routeready::Icon::phone},     {"privacy", routeready::Icon::privacy},
        {"scooter", routeready::Icon::scooter}, {"sliders", routeready::Icon::sliders}, {"vest", routeready::Icon::vest},
    };
    for (const IconName& expected : icons) {
        const std::optional<routeready::Icon> icon = routeready::icon_from_name(expected.name);
        ASSERT_TRUE(icon.has_value()) << expected.name;
        EXPECT_EQ(*icon, expected.icon);
    }
}

TEST(Artwork, ReadsEveryPictureName) {
    const PictureName pictures[] = {
        {"welcome", routeready::Picture::welcome}, {"parcel", routeready::Picture::parcel}, {"town", routeready::Picture::town},
        {"clock", routeready::Picture::clock},     {"ready", routeready::Picture::ready},
    };
    for (const PictureName& expected : pictures) {
        const std::optional<routeready::Picture> picture = routeready::picture_from_name(expected.name);
        ASSERT_TRUE(picture.has_value()) << expected.name;
        EXPECT_EQ(*picture, expected.picture);
    }
}

TEST(Artwork, DoesNotKnowOtherNames) {
    EXPECT_EQ(routeready::icon_from_name("rocket"), std::nullopt);
    EXPECT_EQ(routeready::icon_from_name("Car"), std::nullopt);
    EXPECT_EQ(routeready::picture_from_name("bag"), std::nullopt);
    EXPECT_EQ(routeready::picture_from_name("Welcome"), std::nullopt);
}
