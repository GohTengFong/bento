#include "test_helpers.hpp"
#include "test_types.hpp"

#include <bento/bento.hpp>

#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <map>
#include <set>
#include <utility>
#include <vector>

struct Sample {
    [[=bento::padding_after<1>]] std::uint16_t number;
    bool active;
    std::array<Side, 2> sides;

    bool operator==(const Sample&) const = default;
};

struct [[=bento::big_endian]] BigLists {
    std::vector<std::uint16_t> numbers;
    std::vector<std::uint8_t> bytes;
    std::vector<Sample> samples;
    std::array<std::uint16_t, 2> codes;

    bool operator==(const BigLists&) const = default;
};

static_assert(bento::detail::can_copy_bytes<std::uint32_t, std::endian::native>());
static_assert(bento::detail::can_copy_bytes<char, std::endian::big>());
static_assert(bento::detail::can_copy_bytes<std::byte, std::endian::big>());
static_assert(bento::detail::can_copy_bytes<std::uint32_t, std::endian::little>() !=
              bento::detail::can_copy_bytes<std::uint32_t, std::endian::big>());
static_assert(!bento::detail::can_copy_bytes<bool, std::endian::native>());
static_assert(!bento::detail::can_copy_bytes<Side, std::endian::native>());

static_assert(bento::detail::can_read_fixed<Sample>());
static_assert(bento::detail::can_read_fixed<std::pair<std::uint8_t, bool>>());
static_assert(!bento::detail::can_read_fixed<std::pair<const std::uint8_t, bool>>());
static_assert(!bento::detail::can_read_fixed<BigLists>());

void test_lists() {
    check_layout(std::vector<std::uint16_t>{1, 2}, make_bytes(2, 0, 0, 0, 1, 0, 2, 0), "numbers");
    check_layout(std::vector<std::byte>{std::byte{7}, std::byte{255}},
                 make_bytes(2, 0, 0, 0, 7, 255), "std::byte");
    check_layout(std::vector<bool>{true, false}, make_bytes(2, 0, 0, 0, 1, 0), "vector of bools");
    check_layout(std::vector<double>{}, make_bytes(0, 0, 0, 0), "empty vector");
    check_layout(std::array<std::uint16_t, 2>{1, 2}, make_bytes(1, 0, 2, 0), "array of numbers");
    check_layout(std::vector<Sample>{{1, true, {Side::buy, Side::sell}}},
                 make_bytes(1, 0, 0, 0, 1, 0, 0, 1, 1, 2), "vector of structs");
    check_layout(std::map<std::uint8_t, std::uint16_t>{{1, 2}, {3, 4}},
                 make_bytes(2, 0, 0, 0, 1, 2, 0, 3, 4, 0), "map of numbers");
    check_layout(std::set<std::uint16_t>{1, 2}, make_bytes(2, 0, 0, 0, 1, 0, 2, 0),
                 "set of numbers");
    check_layout(BigLists{{1, 2}, {3, 4}, {{5, false, {Side::sell, Side::buy}}}, {6, 7}},
                 make_bytes(0, 0, 0, 2, 0, 1, 0, 2,
                            0, 0, 0, 2, 3, 4,
                            0, 0, 0, 1, 0, 5, 0, 0, 2, 1,
                            0, 6, 0, 7), "BigLists");
}

void test_pairs() {
    using Pair = std::pair<std::uint8_t, bool>;

    check_layout(std::vector<Pair>{{1, true}, {2, false}}, make_bytes(2, 0, 0, 0, 1, 1, 2, 0),
                 "vector of pairs");
    check_error<std::vector<Pair>>(make_bytes(1, 0, 0, 0, 1, 2), bento::error::invalid_value,
                                   "invalid bool in a pair");
}

void test_errors() {
    check_error<std::vector<std::uint16_t>>(make_bytes(2, 0, 0, 0, 1, 0, 2),
                                            bento::error::input_too_small, "half a number");
    check_error<std::vector<std::uint64_t>>(make_bytes(4, 0, 0, 0, 1, 2, 3, 4),
                                            bento::error::input_too_small, "length too long");
    check_error<std::vector<bool>>(make_bytes(2, 0, 0, 0, 1, 2), bento::error::invalid_value,
                                   "invalid bool");
    check_error<std::vector<Sample>>(make_bytes(2, 0, 0, 0, 1, 0, 0, 1, 1, 2, 1, 0, 0, 1, 1, 9),
                                     bento::error::invalid_value, "invalid enum in a struct");
    check_error<Sample>(make_bytes(1, 0, 0, 7), bento::error::input_too_small,
                        "too short with an invalid bool");

    const Sample original{1, true, {Side::buy, Side::sell}};
    Sample sample = original;
    check(bento::unpack_to(make_bytes(5, 0, 0, 0, 1, 9), sample) ==
              std::unexpected(bento::error::invalid_value), "unpack_to: invalid enum");
    check(sample == original, "unpack_to: value is unchanged");
}

int main() {
    test_lists();
    test_pairs();
    test_errors();

    return report();
}
