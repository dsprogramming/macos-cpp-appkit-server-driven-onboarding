#pragma once

#include <compare>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace routeready {

class Decimal {
public:
    /// Reads digits with at most one point, such as "0.85"; anything else is absent.
    [[nodiscard]] static std::optional<Decimal> parse(std::string_view text);

    /// The shortest way to write the number: 7.50 becomes 7.5, and 20.0 becomes 20.
    [[nodiscard]] std::string text() const;

    /// How many digits stand after the point in the shortest way to write it.
    [[nodiscard]] std::size_t fraction_digits() const;

    /// The number without its fraction, or nothing when it does not fit.
    [[nodiscard]] std::optional<std::uint64_t> floor() const;

    friend Decimal operator*(const Decimal& left, const Decimal& right);
    friend std::strong_ordering operator<=>(const Decimal& left, const Decimal& right);
    friend bool operator==(const Decimal& left, const Decimal& right);

private:
    Decimal() = default;
    Decimal(std::vector<std::uint32_t> coefficient, std::size_t scale);

    void normalize();

    std::vector<std::uint32_t> coefficient_;
    std::size_t scale_ = 0;
};

}  // namespace routeready
