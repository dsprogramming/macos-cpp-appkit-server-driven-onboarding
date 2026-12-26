#include "routeready/domain/decimal.h"

#include <algorithm>
#include <charconv>
#include <compare>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

namespace routeready {

namespace {

constexpr std::uint32_t kBase = 1'000'000'000;
constexpr std::size_t kDigitsPerPart = 9;

std::string digits_of(const std::vector<std::uint32_t>& coefficient) {
    if (coefficient.empty()) return "0";
    std::string digits = std::to_string(coefficient.back());
    for (std::size_t index = coefficient.size() - 1; index-- > 0;) {
        const std::string part = std::to_string(coefficient[index]);
        digits.append(kDigitsPerPart - part.size(), '0');
        digits += part;
    }
    return digits;
}

}  // namespace

Decimal::Decimal(std::vector<std::uint32_t> coefficient, std::size_t scale) : coefficient_(std::move(coefficient)), scale_(scale) {
    normalize();
}

void Decimal::normalize() {
    while (!coefficient_.empty() && coefficient_.back() == 0)
        coefficient_.pop_back();
    if (coefficient_.empty()) {
        scale_ = 0;
        return;
    }
    while (scale_ > 0 && coefficient_.front() % 10 == 0) {
        std::uint64_t remainder = 0;
        for (std::size_t index = coefficient_.size(); index-- > 0;) {
            const std::uint64_t current = remainder * kBase + coefficient_[index];
            coefficient_[index] = static_cast<std::uint32_t>(current / 10);
            remainder = current % 10;
        }
        while (!coefficient_.empty() && coefficient_.back() == 0)
            coefficient_.pop_back();
        --scale_;
    }
}

std::optional<Decimal> Decimal::parse(std::string_view text) {
    std::string digits;
    digits.reserve(text.size());
    std::size_t scale = 0;
    bool point = false;
    for (const char character : text) {
        if (character == '.') {
            if (point) return std::nullopt;
            point = true;
        } else if (character >= '0' && character <= '9') {
            digits.push_back(character);
            if (point) ++scale;
        } else {
            return std::nullopt;
        }
    }
    if (digits.empty()) return std::nullopt;

    // Only the fractional zeros are dropped here; zeros of the whole part stay.
    while (scale > 0 && digits.back() == '0') {
        digits.pop_back();
        --scale;
    }
    if (digits.empty()) return Decimal{};

    const std::size_t first = digits.find_first_not_of('0');
    if (first == std::string::npos) return Decimal{};
    digits.erase(0, first);

    std::vector<std::uint32_t> coefficient;
    for (std::size_t end = digits.size(); end > 0;) {
        const std::size_t begin = end > kDigitsPerPart ? end - kDigitsPerPart : 0;
        std::uint32_t part = 0;
        for (std::size_t index = begin; index < end; ++index) {
            part = part * 10 + static_cast<std::uint32_t>(digits[index] - '0');
        }
        coefficient.push_back(part);
        end = begin;
    }
    return Decimal{std::move(coefficient), scale};
}

std::string Decimal::text() const {
    const std::string digits = digits_of(coefficient_);
    if (scale_ == 0) return digits;
    if (digits.size() > scale_) {
        const std::size_t point = digits.size() - scale_;
        return digits.substr(0, point) + "." + digits.substr(point);
    }
    return "0." + std::string(scale_ - digits.size(), '0') + digits;
}

std::size_t Decimal::fraction_digits() const {
    return scale_;
}

std::optional<std::uint64_t> Decimal::floor() const {
    const std::string decimal = text();
    const std::string_view whole = std::string_view{decimal}.substr(0, decimal.find('.'));
    std::uint64_t value = 0;
    const auto parsed = std::from_chars(whole.data(), whole.data() + whole.size(), value);
    if (parsed.ec != std::errc{} || parsed.ptr != whole.data() + whole.size()) return std::nullopt;
    return value;
}

Decimal operator*(const Decimal& left, const Decimal& right) {
    if (left.coefficient_.empty() || right.coefficient_.empty()) return Decimal{};
    std::vector<std::uint32_t> coefficient(left.coefficient_.size() + right.coefficient_.size() + 1, 0);
    for (std::size_t i = 0; i < left.coefficient_.size(); ++i) {
        std::uint64_t carry = 0;
        for (std::size_t j = 0; j < right.coefficient_.size(); ++j) {
            const std::uint64_t current =
                static_cast<std::uint64_t>(left.coefficient_[i]) * right.coefficient_[j] + coefficient[i + j] + carry;
            coefficient[i + j] = static_cast<std::uint32_t>(current % kBase);
            carry = current / kBase;
        }
        for (std::size_t index = i + right.coefficient_.size(); carry > 0; ++index) {
            const std::uint64_t current = coefficient[index] + carry;
            coefficient[index] = static_cast<std::uint32_t>(current % kBase);
            carry = current / kBase;
        }
    }
    return Decimal{std::move(coefficient), left.scale_ + right.scale_};
}

std::strong_ordering operator<=>(const Decimal& left, const Decimal& right) {
    if (left.coefficient_.empty() || right.coefficient_.empty()) {
        if (left.coefficient_.empty() && right.coefficient_.empty()) return std::strong_ordering::equal;
        return left.coefficient_.empty() ? std::strong_ordering::less : std::strong_ordering::greater;
    }
    const std::size_t scale = std::max(left.scale_, right.scale_);
    std::string left_digits = digits_of(left.coefficient_);
    left_digits.append(scale - left.scale_, '0');
    std::string right_digits = digits_of(right.coefficient_);
    right_digits.append(scale - right.scale_, '0');
    if (left_digits.size() != right_digits.size()) {
        return left_digits.size() < right_digits.size() ? std::strong_ordering::less : std::strong_ordering::greater;
    }
    const int comparison = left_digits.compare(right_digits);
    if (comparison < 0) return std::strong_ordering::less;
    if (comparison > 0) return std::strong_ordering::greater;
    return std::strong_ordering::equal;
}

bool operator==(const Decimal& left, const Decimal& right) {
    return left.coefficient_ == right.coefficient_ && left.scale_ == right.scale_;
}

}  // namespace routeready
