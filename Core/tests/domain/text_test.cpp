#include "domain/text.h"

#include <cstddef>
#include <string_view>

#include <gtest/gtest.h>

namespace {

constexpr std::string_view kWhitespace[] = {
    "\x09",         "\x0A",         "\x0B",         "\x0C",         "\x0D",         "\x20",         "\xC2\xA0",
    "\xE1\x9A\x80", "\xE2\x80\x80", "\xE2\x80\x81", "\xE2\x80\x82", "\xE2\x80\x83", "\xE2\x80\x84", "\xE2\x80\x85",
    "\xE2\x80\x86", "\xE2\x80\x87", "\xE2\x80\x88", "\xE2\x80\x89", "\xE2\x80\x8A", "\xE2\x80\xA8", "\xE2\x80\xA9",
    "\xE2\x80\xAF", "\xE2\x81\x9F", "\xE3\x80\x80", "\xEF\xBB\xBF",
};

}  // namespace

TEST(Text, TreatsEveryContractWhiteSpaceAsWhiteSpace) {
    for (const std::string_view character : kWhitespace) {
        EXPECT_FALSE(routeready::has_non_white_space(character));
        EXPECT_EQ(routeready::trim_white_space(character), std::string_view{});
    }
}

TEST(Text, DoesNotTreatOtherCharactersAsWhiteSpace) {
    EXPECT_TRUE(routeready::has_non_white_space("\xC2\x85"));
    EXPECT_TRUE(routeready::has_non_white_space("\xE2\x80\x8B"));
    EXPECT_TRUE(routeready::has_non_white_space("x"));
    EXPECT_FALSE(routeready::has_non_white_space(""));
}

TEST(Text, TrimsOnlyTheEnds) {
    EXPECT_EQ(routeready::trim_white_space("  hello\t\n"), "hello");
    EXPECT_EQ(routeready::trim_white_space("\xE2\x80\xAFhello\xC2\xA0"), "hello");
    EXPECT_EQ(routeready::trim_white_space("hello world"), "hello world");
    EXPECT_EQ(routeready::trim_white_space("  a b  "), "a b");
    EXPECT_EQ(routeready::trim_white_space("\t\n "), std::string_view{});
    EXPECT_EQ(routeready::trim_white_space(""), std::string_view{});
}

TEST(Text, KeepsWhiteSpaceBetweenTheWords) {
    EXPECT_TRUE(routeready::has_non_white_space(" \xC2\xA0word\xE3\x80\x80"));
    EXPECT_EQ(routeready::trim_white_space(" \xC2\xA0word\xE3\x80\x80"), "word");
}
