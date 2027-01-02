#include "test_helpers.hpp"
#include "test_types.hpp"

#include <bento/bento.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <string>
#include <type_traits>
#include <vector>

struct [[=bento::big_endian]] BigMessage {
    std::string text;
    std::uint16_t id;

    bool operator==(const BigMessage&) const = default;
};

static_assert(!bento::detail::has_fixed_wire_size<std::string>());
static_assert(!bento::detail::has_fixed_wire_size<Player>());
static_assert(!bento::detail::has_fixed_wire_size<std::array<Player, 2>>());
static_assert(std::is_same_v<decltype(bento::pack(Player{})),
                             std::expected<std::vector<std::byte>, bento::error>>);

void test_strings() {
    check_layout(std::string("Ana"), make_bytes(3, 0, 0, 0, 'A', 'n', 'a'), "string");
    check_layout(std::string(), make_bytes(0, 0, 0, 0), "empty string");
    check_layout(std::string("a\0b", 3), make_bytes(3, 0, 0, 0, 'a', 0, 'b'),
                 "string containing zero");
    check_layout(Player{"Ana", 10, {"x", ""}},
                 make_bytes(3, 0, 0, 0, 'A', 'n', 'a', 10, 0,
                            1, 0, 0, 0, 'x', 0, 0, 0, 0), "Player");
    check_layout(BigMessage{"ok", 7}, make_bytes(0, 0, 0, 2, 'o', 'k', 0, 7),
                 "BigMessage");

    check_error<std::string>(make_bytes(0xFF, 0xFF, 0xFF, 0xFF, 'A', 'n', 'a'),
                             bento::error::input_too_small, "string: huge length");
}

int main() {
    test_strings();

    return report();
}
