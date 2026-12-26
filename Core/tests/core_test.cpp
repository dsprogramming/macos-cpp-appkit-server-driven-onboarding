#include <expected>

#include <gtest/gtest.h>

TEST(Core, BuildsWithCxx23) {
    const std::expected<int, int> answer = 42;
    EXPECT_EQ(answer.value(), 42);
}
