#include "test_helpers.hpp"
#include "test_types.hpp"

#include <bento/bento.hpp>

#include <cstdint>
#include <string>
#include <vector>

struct [[=bento::big_endian]] Team {
    std::vector<Player> players;
    std::vector<std::vector<std::uint16_t>> rounds;
    std::vector<Side> sides;
    std::vector<Location> locations;
    std::uint16_t id;

    bool operator==(const Team&) const = default;
};

static_assert(!bento::detail::has_fixed_wire_size<std::vector<std::uint16_t>>());
static_assert(!bento::detail::has_fixed_wire_size<Team>());

void test_vectors() {
    check_layout(std::vector<std::uint16_t>{10, 20}, make_bytes(2, 0, 0, 0, 10, 0, 20, 0),
                 "vector");
    check_layout(std::vector<std::uint16_t>{}, make_bytes(0, 0, 0, 0), "empty vector");
    check_layout(std::vector<bool>{true, false}, make_bytes(2, 0, 0, 0, 1, 0),
                 "vector of bools");
    check_layout(std::vector<std::string>{"Ana", ""},
                 make_bytes(2, 0, 0, 0, 3, 0, 0, 0, 'A', 'n', 'a', 0, 0, 0, 0),
                 "vector of strings");
    check_layout(std::vector<User>{{1, true, 2}, {3, false, 4}},
                 make_bytes(2, 0, 0, 0,
                            1, 0, 0, 0, 1, 2, 0,
                            3, 0, 0, 0, 0, 4, 0), "vector of structs");

    Team team{
        {{"Bo", 5, {"", "x"}}},
        {{1, 2}, {}},
        {Side::sell},
        {{3, 4}},
        6,
    };
    check_layout(team,
                 make_bytes(0, 0, 0, 1,
                            0, 0, 0, 2, 'B', 'o', 0, 5, 0, 0, 0, 0, 0, 0, 0, 1, 'x',
                            0, 0, 0, 2,
                            0, 0, 0, 2, 0, 1, 0, 2,
                            0, 0, 0, 0,
                            0, 0, 0, 1, 2,
                            0, 0, 0, 1, 3, 0, 4, 0,
                            0, 6), "Team");

    check_error<std::vector<std::uint16_t>>(make_bytes(0xFF, 0xFF, 0xFF, 0xFF, 1, 0),
                                            bento::error::input_too_small,
                                            "vector: huge count");
    check_error<std::vector<std::uint16_t>>(make_bytes(2, 0, 0, 0, 1, 0),
                                            bento::error::input_too_small,
                                            "vector: missing element");
    check_error<std::vector<Side>>(make_bytes(2, 0, 0, 0, 1, 9), bento::error::invalid_value,
                                   "vector: unknown enum value");
}

int main() {
    test_vectors();

    return report();
}
