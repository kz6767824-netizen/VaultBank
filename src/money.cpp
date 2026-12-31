#include "bank.hpp"
#include <chrono>
#include <ctime>
#include <limits>

namespace vb {
namespace {
using I = std::int64_t;
using U = std::uint64_t;
constexpr I high = std::numeric_limits<I>::max();
constexpr I low = std::numeric_limits<I>::min();

U magnitude(I value) {
    // The minimum signed integer has no positive signed counterpart.
    return value < 0 ? static_cast<U>(-(value + 1)) + 1 : static_cast<U>(value);
}

bool digit(char c) { return c >= '0' && c <= '9'; }
} // namespace

void require(bool ok, const S &message) {
    if (!ok)
        throw std::runtime_error(message);
}

Money Money::parse(const S &input) {
    constexpr I limit = 9000000000000000;
    constexpr I rupees = limit / 100;
    require(!input.empty() && input.size() <= 64 && digit(input.front()),
            "Enter a PKR amount in digits, for example 1500.25.");
    I whole = 0;
    std::size_t i = 0;
    while (i < input.size() && digit(input[i])) {
        const int d = input[i++] - '0';
        require(whole <= (rupees - d) / 10, "Amount exceeds the PKR limit.");
        whole = whole * 10 + d;
    }
    I value = whole * 100;
    if (i < input.size()) {
        require(input[i] == '.' && (input.size() - i == 2 || input.size() - i == 3),
                "Use one or two digits after the decimal point.");
        ++i;
        for (int place = 10; i < input.size(); ++i, place /= 10) {
            require(digit(input[i]), "Invalid fractional digits.");
            value += (input[i] - '0') * place;
        }
    }
    require(value <= limit, "Amount exceeds the PKR limit.");
    return {value};
}

S Money::str() const {
    const U amount = magnitude(p);
    S whole = std::to_string(amount / 100);
    for (auto i = whole.size(); i > 3; i -= 3)
        whole.insert(i - 3, ",");
    return (p < 0 ? "-PKR " : "PKR ") + whole + "." + std::to_string(amount % 100 + 100).substr(1);
}

Money Money::operator+(Money other) const {
    require(other.p > 0 ? p <= high - other.p : p >= low - other.p, "Money addition overflow.");
    return {p + other.p};
}

Money Money::operator-(Money other) const {
    require(other.p > 0 ? p >= low + other.p : p <= high + other.p, "Money subtraction overflow.");
    return {p - other.p};
}

Money Money::scale(int numerator, int denominator) const {
    require(numerator >= 0 && denominator > 0, "Invalid monetary ratio.");
    if (!numerator)
        return {};
    const U n = static_cast<U>(numerator);
    const U d = static_cast<U>(denominator);
    const U a = magnitude(p);
    const U limit = p < 0 ? magnitude(low) : static_cast<U>(high);
    // Split before multiplying. The remainder and multiplier are bounded by INT_MAX.
    static_assert(std::numeric_limits<int>::digits <= 31);
    const U fraction = ((a % d) * n + d / 2) / d;
    require(a / d <= (limit - fraction) / n, "Money scaling overflow.");
    const U result = a / d * n + fraction;
    if (result == magnitude(low))
        return {low};
    const I signedResult = static_cast<I>(result);
    return {p < 0 ? -signedResult : signedResult};
}

bool validDate(S date) {
    if (date.size() != 10)
        return false;
    for (std::size_t i = 0; i < date.size(); ++i)
        if ((i == 4 || i == 7) ? date[i] != '-' : !digit(date[i]))
            return false;
    const auto year = std::chrono::year{std::stoi(date.substr(0, 4))};
    const auto month = std::chrono::month{static_cast<unsigned>(std::stoi(date.substr(5, 2)))};
    const auto day = std::chrono::day{static_cast<unsigned>(std::stoi(date.substr(8)))};
    return int(year) > 0 && (year / month / day).ok();
}

S now() {
    const auto t = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
    std::tm utc{};
#ifdef _WIN32
    require(gmtime_s(&utc, &t) == 0, "UTC time unavailable.");
#else
    require(gmtime_r(&t, &utc) != nullptr, "UTC time unavailable.");
#endif
    char output[21]{};
    require(std::strftime(output, sizeof output, "%Y-%m-%dT%H:%M:%SZ", &utc) == 20,
            "UTC time unavailable.");
    return output;
}
} // namespace vb
