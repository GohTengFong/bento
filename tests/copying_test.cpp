#include "test_helpers.hpp"
#include "test_types.hpp"

#include <bento/bento.hpp>

#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <map>
#include <set>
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

int main() {
    test_lists();

    return report();
}
