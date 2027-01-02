#include "test_helpers.hpp"
#include "test_types.hpp"

#include <bento/bento.hpp>

#include <array>
#include <cstdint>
#include <string>
#include <utility>

static_assert(bento::wire_size<std::pair<std::uint8_t, std::uint32_t>>() == 5);
static_assert(bento::wire_size<std::pair<const std::uint8_t, Location>>() == 5);
static_assert(!bento::detail::has_fixed_wire_size<std::pair<const std::string, int>>());
static_assert(!bento::detail::has_fixed_wire_size<std::pair<int, std::string>>());

void test_pairs() {
    check_layout(std::pair<std::uint8_t, std::uint16_t>{1, 5}, make_bytes(1, 5, 0), "pair");
    check_layout(std::pair<std::string, std::uint16_t>{"hi", 5},
                 make_bytes(2, 0, 0, 0, 'h', 'i', 5, 0), "pair with a string first");
    check_layout(std::pair<std::uint16_t, std::string>{5, "hi"},
                 make_bytes(5, 0, 2, 0, 0, 0, 'h', 'i'), "pair with a string second");
    check_layout(std::pair<std::pair<std::uint8_t, bool>, Location>{{1, true}, {2, 3}},
                 make_bytes(1, 1, 2, 0, 3, 0), "nested pair");
    check_layout(std::array<std::pair<std::uint8_t, Side>, 2>{{{1, Side::buy}, {2, Side::sell}}},
                 make_bytes(1, 1, 2, 2), "array of pairs");

    check_error<std::pair<bool, std::uint8_t>>(make_bytes(2, 1), bento::error::invalid_value,
                                               "pair: invalid first");
    check_error<std::pair<std::uint8_t, Side>>(make_bytes(1, 9), bento::error::invalid_value,
                                               "pair: invalid second");

    Login invalid{std::string(256, 'a'), ""};
    check_length_too_large(std::pair<std::uint8_t, Login>{1, invalid}, "inside a pair");
}

int main() {
    test_pairs();

    return report();
}
