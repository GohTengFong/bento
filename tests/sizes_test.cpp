#include "test_helpers.hpp"

#include <array>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

struct Empty {
    bool operator==(const Empty&) const = default;
};

struct Padded {
    [[=bento::padding_after<std::numeric_limits<std::size_t>::max() / 2>]] std::byte tag;
};

struct WideCount {
    [[=bento::length_type<std::uint64_t>]] std::vector<Padded> items;
};

void test_zero_width() {
    check_layout(std::vector<Empty>(2), make_bytes(2, 0, 0, 0), "empty structs");
    check_layout(std::vector<std::array<std::string, 0>>(2), make_bytes(2, 0, 0, 0),
                 "zero-length arrays");
    check_layout(std::vector<Empty>(65536), make_bytes(0, 0, 1, 0), "maximum empty count");
    check_length_too_large(std::vector<Empty>(65537), "empty count over limit");

    std::vector<Empty> original(2);
    auto result = bento::unpack_to(make_bytes(1, 0, 1, 0), original);
    check(result == std::unexpected(bento::error::length_too_large) && original.size() == 2,
          "excessive zero-width count leaves destination unchanged");
}

void test_overflow() {
    WideCount value{{Padded{}, Padded{}}};
    std::array<std::byte, 8> output{};
    auto original = output;
    auto packed = bento::pack(value);
    check(!packed && packed.error() == bento::error::length_too_large, "pack overflow");
    check(bento::pack_to(value, output) == std::unexpected(bento::error::length_too_large) &&
              output == original, "overflow leaves buffer unchanged");

    check_error<WideCount>(make_bytes(2, 0, 0, 0, 0, 0, 0, 0, 1, 2),
                           bento::error::input_too_small, "count times width would wrap");

    try {
        (void)bento::wire_size(value);
        check(false, "wire_size must report overflow");
    } catch (const std::overflow_error&) {
    }

    auto sum = bento::pack(std::pair{std::vector<Padded>(1), Padded{}});
    check(!sum && sum.error() == bento::error::length_too_large, "pair size overflow");
}

int main() {
    test_zero_width();
    test_overflow();
    return report();
}
