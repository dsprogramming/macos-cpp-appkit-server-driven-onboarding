#include <routeready/domain/ids.h>

#include <string>

#include <gtest/gtest.h>

TEST(Ids, CompareAndEquateByValue) {
    EXPECT_EQ(routeready::StepId{"alpha"}, routeready::StepId{"alpha"});
    EXPECT_LT(routeready::StepId{"alpha"}, routeready::StepId{"beta"});
    EXPECT_EQ(routeready::OptionId{"alpha"}, routeready::OptionId{"alpha"});
    EXPECT_NE(routeready::OptionId{"alpha"}, routeready::OptionId{"beta"});
}

TEST(Ids, MatchTheIdPattern) {
    EXPECT_TRUE(routeready::is_valid_id("a"));
    EXPECT_TRUE(routeready::is_valid_id("a0_-"));
    EXPECT_TRUE(routeready::is_valid_id(std::string(64, 'a')));

    EXPECT_FALSE(routeready::is_valid_id(""));
    EXPECT_FALSE(routeready::is_valid_id("A"));
    EXPECT_FALSE(routeready::is_valid_id("1a"));
    EXPECT_FALSE(routeready::is_valid_id("a b"));
    EXPECT_FALSE(routeready::is_valid_id(std::string(65, 'a')));
}
