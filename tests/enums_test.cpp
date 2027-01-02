#include "test_helpers.hpp"
#include "test_types.hpp"

#include <bento/bento.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <format>
#include <vector>

enum class UserId : std::uint16_t {};

struct [[=bento::big_endian]] RawData {
    std::byte flags;
    std::array<std::byte, 3> reserved;
    std::vector<std::byte> payload;
    UserId user_id;

    bool operator==(const RawData&) const = default;
};

static_assert(bento::wire_size<Side>() == 1);
static_assert(bento::wire_size<Status>() == 4);
static_assert(bento::wire_size<Level>() == 4);
static_assert(bento::wire_size<Order>() == 11);
static_assert(bento::detail::has_fixed_wire_size<Order>());

void test_enums() {
    check_layout(Side::sell, make_bytes(2), "Side");
    check_layout(Status::closed, make_bytes(2, 0, 0, 0), "Status");
    check_layout(low, make_bytes(0xFF, 0xFF, 0xFF, 0xFF), "Level");
    check_layout(Order{1, Side::buy, Status::closed, high},
                 make_bytes(0, 1, 1, 0, 0, 0, 2, 0, 0, 0, 1), "Order");

    for (int value = 0; value < 256; ++value) {
        if (value != 1 && value != 2) {
            check_error<Side>(make_bytes(value), bento::error::invalid_value,
                              std::format("Side: {} is unknown", value));
        }
    }

    check_error<Status>(make_bytes(3, 0, 0, 0), bento::error::invalid_value,
                        "Status: unknown value");
    check_error<Level>(make_bytes(0, 0, 0, 0), bento::error::invalid_value,
                       "Level: unknown value");
    check_error<Status>(make_bytes(1, 0, 0), bento::error::input_too_small,
                        "Status: too short");
}

void test_enums_without_names() {
    check_layout(std::byte{200}, make_bytes(200), "std::byte");
    check_layout(UserId{1000}, make_bytes(0xE8, 0x03), "UserId");
    check_layout(RawData{std::byte{1}, {std::byte{2}, std::byte{3}, std::byte{4}},
                         {std::byte{0xFF}, std::byte{0}}, UserId{1000}},
                 make_bytes(1, 2, 3, 4, 0, 0, 0, 2, 0xFF, 0, 0x03, 0xE8), "RawData");

    for (int number = 0; number < 256; ++number) {
        check(bento::unpack<std::byte>(make_bytes(number)) == static_cast<std::byte>(number),
              std::format("std::byte: {}", number));
    }
}

int main() {
    test_enums();
    test_enums_without_names();

    return report();
}
