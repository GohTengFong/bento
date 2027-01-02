#include "test_helpers.hpp"
#include "test_types.hpp"

#include <bento/bento.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <format>
#include <span>

struct Stock {
    std::array<char, 4> symbol;
    std::array<std::uint16_t, 2> prices;

    bool operator==(const Stock&) const = default;
};

struct [[=bento::big_endian]] Grid {
    std::array<std::array<std::uint16_t, 2>, 2> cells;
    std::array<Side, 2> sides;
    std::array<Location, 1> locations;
    std::array<Battery, 2> batteries;

    bool operator==(const Grid&) const = default;
};

static_assert(bento::wire_size<Stock>() == 8);
static_assert(bento::wire_size<Grid>() == 18);
static_assert(bento::wire_size<std::array<std::uint32_t, 0>>() == 0);
static_assert(bento::detail::has_fixed_wire_size<Grid>());

void test_arrays() {
    check_layout(std::array<std::uint16_t, 3>{1, 2, 3}, make_bytes(1, 0, 2, 0, 3, 0), "array");
    check_layout(Stock{{'A', 'B', 'C', 'D'}, {1, 2}},
                 make_bytes('A', 'B', 'C', 'D', 1, 0, 2, 0), "Stock");

    Grid grid{
        {{{1, 2}, {3, 4}}},
        {Side::buy, Side::sell},
        {{{5, 6}}},
        {{{7}, {8}}},
    };
    std::array<std::byte, 18> bytes = make_bytes(0, 1, 0, 2, 0, 3, 0, 4,
                                                 1, 2,
                                                 5, 0, 6, 0,
                                                 0, 7, 0, 8);
    check_layout(grid, bytes, "Grid");

    for (std::size_t size = 0; size < bytes.size(); ++size) {
        check_error<Grid>(std::span(bytes).first(size), bento::error::input_too_small,
                          std::format("Grid: {} bytes is too small", size));
    }

    check_error<std::array<bool, 3>>(make_bytes(1, 0, 7), bento::error::invalid_value,
                                     "array: invalid bool");
    check_error<std::array<Side, 2>>(make_bytes(1, 9), bento::error::invalid_value,
                                     "array: unknown enum value");
}

int main() {
    test_arrays();

    return report();
}
