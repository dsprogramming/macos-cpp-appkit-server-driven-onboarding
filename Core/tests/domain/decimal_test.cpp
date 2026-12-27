#include <routeready/domain/decimal.h>

#include <compare>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <string_view>

#include <gtest/gtest.h>

namespace {

routeready::Decimal decimal(std::string_view text) {
    return *routeready::Decimal::parse(text);
}

}  // namespace

TEST(Decimal, ReadsDigitsWithAtMostOnePoint) {
    EXPECT_EQ(decimal("0.85").text(), "0.85");
    EXPECT_EQ(decimal("42").text(), "42");
    EXPECT_EQ(decimal("0").text(), "0");
    EXPECT_EQ(decimal(".5").text(), "0.5");
    EXPECT_EQ(decimal("7.").text(), "7");
    EXPECT_EQ(decimal("007").text(), "7");
    EXPECT_EQ(decimal("00.500").text(), "0.5");
}

TEST(Decimal, RejectsAnythingElse) {
    for (const std::string_view text : {"", ".", "1.2.3", "-1", "+1", "1e3", " 1", "1 ", "1,5", "1 000", "١٢"}) {
        EXPECT_FALSE(routeready::Decimal::parse(text).has_value()) << text;
    }
}

TEST(Decimal, WritesTheShortestText) {
    EXPECT_EQ(decimal("7.50").text(), "7.5");
    EXPECT_EQ(decimal("20.0").text(), "20");
    EXPECT_EQ(decimal("0.0500").text(), "0.05");
    EXPECT_EQ(decimal("000").text(), "0");
    EXPECT_EQ(decimal("100.00").text(), "100");
    EXPECT_EQ(decimal("1.010").text(), "1.01");
}

TEST(Decimal, DropsALongRunOfTrailingZerosOfTheFraction) {
    const std::string long_text = "0.1" + std::string(100000, '0');
    const auto long_decimal = decimal(long_text);
    EXPECT_EQ(long_decimal.text(), "0.1");
    EXPECT_EQ(long_decimal.fraction_digits(), std::size_t{1});
    EXPECT_EQ(long_decimal, decimal("0.1"));
}

TEST(Decimal, CountsFractionDigitsInTheShortestText) {
    EXPECT_EQ(decimal("7.500").fraction_digits(), std::size_t{1});
    EXPECT_EQ(decimal("20.0").fraction_digits(), std::size_t{0});
    EXPECT_EQ(decimal("0.00100").fraction_digits(), std::size_t{3});
    EXPECT_EQ(decimal("0").fraction_digits(), std::size_t{0});
}

TEST(Decimal, OrdersByValue) {
    EXPECT_EQ(decimal("2") <=> decimal("10"), std::strong_ordering::less);
    EXPECT_EQ(decimal("10") <=> decimal("2"), std::strong_ordering::greater);
    EXPECT_EQ(decimal("2.40") <=> decimal("2.4"), std::strong_ordering::equal);
    EXPECT_EQ(decimal("1.09") <=> decimal("1.1"), std::strong_ordering::less);
    EXPECT_EQ(decimal("0") <=> decimal("0.0001"), std::strong_ordering::less);
    EXPECT_EQ(decimal("9.999") <=> decimal("10"), std::strong_ordering::less);
    EXPECT_EQ(decimal("1000000000") <=> decimal("999999999.999999999"), std::strong_ordering::greater);
    EXPECT_EQ(decimal("1.500"), decimal("1.5"));
    EXPECT_FALSE(decimal("1.5") == decimal("1.49"));
}

TEST(Decimal, MultipliesWithoutLosingAStop) {
    const auto product = decimal("2.4") * decimal("25") * decimal("1.15");
    EXPECT_EQ(product.text(), "69");
    EXPECT_EQ(product.floor(), 69U);
}

TEST(Decimal, MultipliesFractionsExactly) {
    EXPECT_EQ((decimal("0.1") * decimal("0.2")).text(), "0.02");
    EXPECT_EQ((decimal("1.25") * decimal("0.8")).text(), "1");
    EXPECT_EQ((decimal("12.34") * decimal("100")).text(), "1234");
    EXPECT_EQ((decimal("0.000") * decimal("123.45")).text(), "0");
}

TEST(Decimal, MultipliesOverTheBorderOfOnePart) {
    EXPECT_EQ((decimal("999999999") * decimal("999999999")).text(), "999999998000000001");
    EXPECT_EQ((decimal("1000000000") * decimal("1000000000")).text(), "1000000000000000000");
    EXPECT_EQ((decimal("1234567890") * decimal("9876543210")).text(), "12193263111263526900");
}

TEST(Decimal, RoundsDownOnlyInFloor) {
    EXPECT_EQ(decimal("69.99").floor(), 69U);
    EXPECT_EQ(decimal("0.999").floor(), 0U);
    EXPECT_EQ(decimal("1.2300").text(), "1.23");
    EXPECT_EQ(decimal("18446744073709551615.99").floor(), std::numeric_limits<std::uint64_t>::max());
    EXPECT_EQ(decimal("18446744073709551616").floor(), std::nullopt);
}

TEST(Decimal, HoldsNumbersOfOneHundredDigits) {
    const std::string nines(100, '9');
    EXPECT_EQ(decimal(nines).text(), nines);
    EXPECT_EQ(decimal(nines).floor(), std::nullopt);
    EXPECT_EQ((decimal(nines) * decimal(nines)).text(), std::string(99, '9') + "8" + std::string(99, '0') + "1");

    const std::string fraction = "0." + std::string(100, '1');
    EXPECT_EQ(decimal(fraction).text(), fraction);
    EXPECT_EQ(decimal(fraction).fraction_digits(), std::size_t{100});
}
