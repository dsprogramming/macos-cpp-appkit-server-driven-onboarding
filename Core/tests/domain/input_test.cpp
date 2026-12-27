#include "routeready/domain/input.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace {

routeready::InputContent hours(std::string_view minimum, std::string_view maximum, std::size_t decimals) {
    return routeready::InputContent{
        .label = "Hours",
        .icon = std::nullopt,
        .field = "Hours",
        .placeholder = std::nullopt,
        .unit = "hours",
        .minimum = *routeready::Decimal::parse(minimum),
        .maximum = *routeready::Decimal::parse(maximum),
        .decimals = decimals,
    };
}

routeready::InputContent usual_hours() {
    return hours("5", "60", 2);
}

}  // namespace

TEST(Input, RejectsWhitespaceOnlyTextAsEmpty) {
    const routeready::InputContent content = usual_hours();
    const std::string_view texts[] = {
        "",
        " \t\n",
        "\xC2\xA0",
        "\xE3\x80\x80",
    };
    for (const std::string_view text : texts) {
        SCOPED_TRACE(text);
        const auto result = routeready::parse_input(text, content);
        ASSERT_FALSE(result.has_value());
        EXPECT_EQ(result.error(), routeready::InputError{routeready::Empty{}});
    }
}

TEST(Input, RejectsTextThatIsNotANumber) {
    const routeready::InputContent content = usual_hours();
    const std::string_view texts[] = {
        "abc", "1 000", "-5", "1e3", "1.2.3", "1,2,3", "1,2.3", "1.2,3", ".", ",", "+5", "5%", "\xEF\xBC\x95",
    };
    for (const std::string_view text : texts) {
        SCOPED_TRACE(text);
        const auto result = routeready::parse_input(text, content);
        ASSERT_FALSE(result.has_value());
        EXPECT_EQ(result.error(), routeready::InputError{routeready::NotANumber{}});
    }
}

TEST(Input, ReadsADigitStringWithOnePointOrComma) {
    const routeready::InputContent content = hours("0", "60", 2);
    const std::pair<std::string_view, std::string_view> cases[] = {
        {"5", "5"}, {"007", "7"}, {"7.", "7"}, {".5", "0.5"}, {"7,5", "7.5"}, {" 007.500 ", "7.5"}, {",5", "0.5"},
    };
    for (const auto& [text, expected] : cases) {
        SCOPED_TRACE(text);
        const auto result = routeready::parse_input(text, content);
        ASSERT_TRUE(result.has_value());
        EXPECT_EQ(*result, *routeready::Decimal::parse(expected));
    }
}

TEST(Input, AllowsBothLimits) {
    const routeready::InputContent content = usual_hours();
    EXPECT_TRUE(routeready::parse_input("5", content).has_value());
    EXPECT_TRUE(routeready::parse_input("60", content).has_value());
    EXPECT_TRUE(routeready::parse_input("5.00", content).has_value());
    EXPECT_TRUE(routeready::parse_input("60.00", content).has_value());
}

TEST(Input, RejectsNumbersOutsideTheLimits) {
    const routeready::InputContent content = usual_hours();
    const std::string_view texts[] = {"4.99", "60.01"};
    for (const std::string_view text : texts) {
        SCOPED_TRACE(text);
        const auto result = routeready::parse_input(text, content);
        ASSERT_FALSE(result.has_value());
        EXPECT_EQ(result.error(), (routeready::InputError{routeready::OutOfRange{content.minimum, content.maximum}}));
    }
}

TEST(Input, RejectsMoreFractionDigitsThanAllowed) {
    const routeready::InputContent content = usual_hours();
    const auto result = routeready::parse_input("20.555", content);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), routeready::InputError{routeready::TooPrecise{content.decimals}});
}

TEST(Input, ReportsPrecisionBeforeRange) {
    const routeready::InputContent content = usual_hours();
    const auto result = routeready::parse_input("4.555", content);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), routeready::InputError{routeready::TooPrecise{content.decimals}});
}

TEST(Input, IgnoresTrailingZerosOfTheShortestForm) {
    const routeready::InputContent content = hours("7", "8", 1);
    const auto result = routeready::parse_input("7.500", content);
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, *routeready::Decimal::parse("7.5"));
}
