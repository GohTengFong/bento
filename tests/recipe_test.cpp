#include "test_helpers.hpp"
#include "test_types.hpp"

#include <bento/bento.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

class DateRange {
public:
    DateRange() = default;
    DateRange(std::int32_t start, std::int32_t end) : start_(start), end_(end) {}

    std::int32_t start() const { return start_; }
    std::int32_t end() const { return end_; }

    bool operator==(const DateRange&) const = default;

private:
    std::int32_t start_ = 0;
    std::int32_t end_ = 0;
};

struct DateRangeData {
    std::int32_t start;
    std::int32_t end;
};

template<>
struct bento::recipe<DateRange> {
    static DateRangeData to_data(const DateRange& range) {
        return {range.start(), range.end()};
    }

    static std::expected<DateRange, bento::error> from_data(const DateRangeData& data) {
        if (data.start > data.end) {
            return std::unexpected(bento::error::invalid_value);
        }

        return DateRange(data.start, data.end);
    }
};

class Username {
public:
    Username() = default;
    explicit Username(std::string text) : text_(std::move(text)) {}

    const std::string& text() const { return text_; }

    bool operator==(const Username&) const = default;

private:
    std::string text_;
};

struct UsernameData {
    [[=bento::length_type<std::uint8_t>]] std::string text;
};

template<>
struct bento::recipe<Username> {
    static UsernameData to_data(const Username& username) {
        return {username.text()};
    }

    static std::expected<Username, bento::error> from_data(const UsernameData& data) {
        return Username(data.text);
    }
};

struct [[=bento::big_endian]] Booking {
    std::uint16_t id;
    DateRange dates;
    std::array<DateRange, 2> alternatives;
    std::vector<Username> guests;

    bool operator==(const Booking&) const = default;
};

static_assert(bento::detail::has_recipe_v<DateRange>);
static_assert(!bento::detail::has_recipe_v<User>);
static_assert(std::is_same_v<bento::detail::recipe_data_t<DateRange>, DateRangeData>);
static_assert(bento::detail::has_fixed_wire_size<DateRange>());
static_assert(!bento::detail::has_fixed_wire_size<Username>());
static_assert(bento::wire_size<DateRange>() == 8);

void test_recipe() {
    check_layout(DateRange(3, 9), make_bytes(3, 0, 0, 0, 9, 0, 0, 0), "DateRange");
    check_layout(Username("Ana"), make_bytes(3, 'A', 'n', 'a'), "Username");
    check_layout(Booking{1, DateRange(3, 9), {DateRange(1, 2), DateRange(4, 5)},
                         {Username("Ana"), Username("")}},
                 make_bytes(0, 1,
                            0, 0, 0, 3, 0, 0, 0, 9,
                            0, 0, 0, 1, 0, 0, 0, 2, 0, 0, 0, 4, 0, 0, 0, 5,
                            0, 0, 0, 2, 3, 'A', 'n', 'a', 0), "Booking");

    check_error<DateRange>(make_bytes(9, 0, 0, 0, 3, 0, 0, 0), bento::error::invalid_value,
                           "DateRange: start after end");

    Booking unchanged{1, DateRange(3, 9), {}, {}};
    Booking booking = unchanged;
    std::array<std::byte, 30> invalid{};
    invalid[5] = std::byte{9};
    check(bento::unpack_to(invalid, booking) == std::unexpected(bento::error::invalid_value),
          "Booking: start after end");
    check(booking == unchanged, "Booking: unchanged after an error");

    check(bento::pack(Username(std::string(255, 'a'))).has_value(), "Username: 255 characters fit");
    check_length_too_large(Username(std::string(256, 'a')), "Username: 256 characters");
    check_length_too_large(Booking{1, {}, {}, {Username(std::string(256, 'a'))}},
                           "Booking: 256 characters");
}

int main() {
    test_recipe();

    return report();
}
