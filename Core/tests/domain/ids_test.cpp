#include <routeready/domain/ids.h>

#include <gtest/gtest.h>

TEST(Ids, CompareAndEquateByValue) {
    EXPECT_EQ(routeready::StepId{"alpha"}, routeready::StepId{"alpha"});
    EXPECT_LT(routeready::StepId{"alpha"}, routeready::StepId{"beta"});
    EXPECT_EQ(routeready::OptionId{"alpha"}, routeready::OptionId{"alpha"});
    EXPECT_NE(routeready::OptionId{"alpha"}, routeready::OptionId{"beta"});
}
