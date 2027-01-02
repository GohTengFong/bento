#include "test_helpers.hpp"
#include "test_types.hpp"

#include <bento/bento.hpp>

#include <array>
#include <compare>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <unordered_set>
#include <vector>

struct Point {
    std::uint8_t x;
    std::uint16_t y;

    auto operator<=>(const Point&) const = default;
};

struct [[=bento::big_endian]] Article {
    [[=bento::length_type<std::uint8_t>]] std::set<std::uint16_t> tags;
    [[=bento::padding_after<2>]] std::unordered_set<std::uint16_t> readers;
    std::uint16_t id;

    bool operator==(const Article&) const = default;
};

static_assert(!bento::detail::has_fixed_wire_size<std::set<int>>());
static_assert(!bento::detail::has_fixed_wire_size<std::unordered_set<int>>());

void test_sets() {
    check_layout(std::set<std::uint16_t>{9, 5}, make_bytes(2, 0, 0, 0, 5, 0, 9, 0), "set");
    check_layout(std::set<std::uint16_t>{}, make_bytes(0, 0, 0, 0), "empty set");
    check_layout(std::set<std::uint8_t, std::greater<>>{5, 9}, make_bytes(2, 0, 0, 0, 9, 5),
                 "set with a custom order");
    check_layout(std::set<std::string>{"b", ""},
                 make_bytes(2, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 'b'), "set of strings");
    check_layout(std::set<Side>{Side::sell, Side::buy}, make_bytes(2, 0, 0, 0, 1, 2),
                 "set of enums");
    check_layout(std::set<Point>{{2, 3}, {1, 5}}, make_bytes(2, 0, 0, 0, 1, 5, 0, 2, 3, 0),
                 "set of structs");
    check_layout(std::set<std::set<std::uint8_t>>{{1, 2}, {}},
                 make_bytes(2, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 1, 2), "set of sets");
    check_layout(std::map<std::uint8_t, std::set<std::uint8_t>>{{7, {1, 2}}},
                 make_bytes(1, 0, 0, 0, 7, 2, 0, 0, 0, 1, 2), "map of sets");
    check_layout(Article{{2, 3}, {4}, 5},
                 make_bytes(2, 0, 2, 0, 3, 0, 0, 0, 1, 0, 4, 0, 0, 0, 5), "Article");
}

void test_unordered_sets() {
    std::set<std::uint16_t> set;
    std::unordered_set<std::uint16_t> unordered_set;
    for (std::uint16_t element = 0; element < 200; ++element) {
        set.insert(element);
        unordered_set.insert(element);
    }

    check_layout(std::unordered_set<std::string>{"a"}, make_bytes(1, 0, 0, 0, 1, 0, 0, 0, 'a'),
                 "unordered_set");
    check_layout(std::unordered_set<std::uint8_t>{}, make_bytes(0, 0, 0, 0),
                 "empty unordered_set");

    check(bento::unpack<std::unordered_set<std::uint16_t>>(pack_bytes(unordered_set)) ==
              unordered_set, "unordered_set: round trip");
    check(bento::unpack<std::unordered_set<std::uint16_t>>(pack_bytes(set)) == unordered_set,
          "set to unordered_set");
    check(bento::unpack<std::set<std::uint16_t>>(pack_bytes(unordered_set)) == set,
          "unordered_set to set");
    check(bento::unpack<std::vector<std::uint16_t>>(pack_bytes(set))->size() == 200,
          "set to vector");
}

void test_duplicates() {
    std::array<std::byte, 7> bytes = make_bytes(3, 0, 0, 0, 5, 9, 5);

    check(bento::unpack<std::set<std::uint8_t>>(bytes) == std::set<std::uint8_t>{5, 9},
          "set: duplicates are kept once");
    check(bento::unpack<std::unordered_set<std::uint8_t>>(bytes) ==
              std::unordered_set<std::uint8_t>{5, 9}, "unordered_set: duplicates are kept once");
}

void test_lengths() {
    Article article{{}, {}, 5};
    for (std::uint16_t tag = 0; tag < 255; ++tag) {
        article.tags.insert(tag);
    }
    check(bento::unpack<Article>(pack_bytes(article)) == article, "255 elements fit");

    article.tags.insert(255);
    check_length_too_large(article, "256 elements");

    check_error<std::set<std::uint8_t>>(make_bytes(0xFF, 0xFF, 0xFF, 0xFF, 1),
                                        bento::error::input_too_small, "set: huge length");
}

void test_invalid_elements() {
    check_error<std::set<Side>>(make_bytes(1, 0, 0, 0, 9), bento::error::invalid_value,
                                "set: unknown enum value");
    check_error<std::unordered_set<bool>>(make_bytes(1, 0, 0, 0, 2), bento::error::invalid_value,
                                          "unordered_set: invalid bool");
}

int main() {
    test_sets();
    test_unordered_sets();
    test_duplicates();
    test_lengths();
    test_invalid_elements();

    return report();
}
