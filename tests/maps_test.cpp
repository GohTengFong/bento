#include "test_helpers.hpp"
#include "test_types.hpp"

#include <bento/bento.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

struct [[=bento::big_endian]] Shop {
    std::pair<std::uint16_t, Side> offer;
    [[=bento::length_type<std::uint8_t>]] std::map<std::uint16_t, std::string> names;
    std::unordered_map<std::uint8_t, Location> locations;
    std::uint16_t id;

    bool operator==(const Shop&) const = default;
};

static_assert(!bento::detail::has_fixed_wire_size<std::map<int, int>>());
static_assert(!bento::detail::has_fixed_wire_size<std::unordered_map<int, int>>());

void test_maps() {
    using Scores = std::map<std::uint8_t, std::uint16_t>;
    using UnorderedScores = std::unordered_map<std::uint8_t, std::uint16_t>;

    check_layout(Scores{{2, 7}, {1, 5}}, make_bytes(2, 0, 0, 0, 1, 5, 0, 2, 7, 0), "map");
    check_layout(Scores{}, make_bytes(0, 0, 0, 0), "empty map");
    check_layout(std::map<std::uint8_t, std::uint8_t, std::greater<>>{{1, 5}, {2, 7}},
                 make_bytes(2, 0, 0, 0, 2, 7, 1, 5), "map with a custom order");
    check_layout(std::map<std::string, std::vector<std::uint8_t>>{{"a", {1, 2}}, {"", {}}},
                 make_bytes(2, 0, 0, 0,
                            0, 0, 0, 0, 0, 0, 0, 0,
                            1, 0, 0, 0, 'a', 2, 0, 0, 0, 1, 2), "map of strings to vectors");
    check_layout(std::map<std::uint8_t, Scores>{{1, {{2, 3}}}, {4, {}}},
                 make_bytes(2, 0, 0, 0,
                            1, 1, 0, 0, 0, 2, 3, 0,
                            4, 0, 0, 0, 0), "map of maps");
    check_layout(UnorderedScores{{1, 5}}, make_bytes(1, 0, 0, 0, 1, 5, 0), "unordered_map");
    check_layout(UnorderedScores{}, make_bytes(0, 0, 0, 0), "empty unordered_map");

    check_layout(Shop{{1, Side::sell}, {{2, "x"}, {3, ""}}, {{4, {5, 6}}}, 7},
                 make_bytes(0, 1, 2,
                            2, 0, 2, 0, 0, 0, 1, 'x', 0, 3, 0, 0, 0, 0,
                            0, 0, 0, 1, 4, 5, 0, 6, 0,
                            0, 7), "Shop");

    Scores scores;
    UnorderedScores unordered_scores;
    for (int key = 0; key < 200; ++key) {
        scores[key] = key * 3;
        unordered_scores[key] = key * 3;
    }
    check(bento::unpack<UnorderedScores>(pack_bytes(unordered_scores)) == unordered_scores,
          "unordered_map: round trip");
    check(bento::unpack<UnorderedScores>(pack_bytes(scores)) == unordered_scores,
          "map to unordered_map");
    check(bento::unpack<Scores>(pack_bytes(unordered_scores)) == scores,
          "unordered_map to map");

    std::array<std::byte, 10> duplicate = make_bytes(2, 0, 0, 0, 1, 5, 0, 1, 7, 0);
    check(bento::unpack<Scores>(duplicate) == Scores{{1, 7}}, "map: keeps the last duplicate");
    check(bento::unpack<UnorderedScores>(duplicate) == UnorderedScores{{1, 7}},
          "unordered_map: keeps the last duplicate");

    Shop shop{{1, Side::buy}, {}, {}, 7};
    for (std::uint16_t key = 0; key < 255; ++key) {
        shop.names[key] = "x";
    }
    check(bento::unpack<Shop>(pack_bytes(shop)) == shop, "map: 255 elements fit");
    shop.names[255] = "x";
    check_length_too_large(shop, "map: 256 elements");

    Login invalid{std::string(256, 'a'), ""};
    check_length_too_large(std::map<std::uint8_t, Login>{{1, invalid}}, "inside a map");

    check_error<Scores>(make_bytes(0xFF, 0xFF, 0xFF, 0xFF, 1, 5, 0),
                        bento::error::input_too_small, "map: huge length");
    check_error<std::map<std::uint8_t, Side>>(make_bytes(1, 0, 0, 0, 1, 9),
                                              bento::error::invalid_value,
                                              "map: unknown enum value");
}

int main() {
    test_maps();

    return report();
}
