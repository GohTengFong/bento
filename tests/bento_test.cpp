#include <bento/bento.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <format>
#include <limits>
#include <print>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

struct User {
    std::uint32_t id;
    bool active;
    std::uint16_t age;

    bool operator==(const User&) const = default;
};

struct [[=bento::big_endian]] BigUser {
    std::uint32_t id;
    bool active;
    std::uint16_t age;

    bool operator==(const BigUser&) const = default;
};

struct Address {
    std::uint32_t zip;
    bool verified;

    bool operator==(const Address&) const = default;
};

struct Person {
    Address address;
    std::uint16_t age;

    bool operator==(const Person&) const = default;
};

struct [[=bento::little_endian]] Location {
    std::uint16_t x;
    std::uint16_t y;

    bool operator==(const Location&) const = default;
};

struct Battery {
    std::uint16_t level;

    bool operator==(const Battery&) const = default;
};

struct [[=bento::big_endian]] Packet {
    std::uint16_t id;
    Location location;
    Battery battery;

    bool operator==(const Packet&) const = default;
};

struct Reading {
    float temperature;
    double pressure;

    bool operator==(const Reading&) const = default;
};

struct [[=bento::big_endian]] BigReading {
    float temperature;
    double pressure;

    bool operator==(const BigReading&) const = default;
};

struct Numbers {
    std::uint8_t u8;
    std::int8_t i8;
    std::uint16_t u16;
    std::int16_t i16;
    std::uint32_t u32;
    std::int32_t i32;
    std::uint64_t u64;
    std::int64_t i64;

    bool operator==(const Numbers&) const = default;
};

enum class Side : std::uint8_t {
    buy = 1,
    sell = 2,
};

enum class Status {
    active = 1,
    closed = 2,
};

enum Level {
    low = -1,
    high = 1,
};

struct [[=bento::big_endian]] Order {
    std::uint16_t id;
    Side side;
    Status status;
    Level level;

    bool operator==(const Order&) const = default;
};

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

struct Player {
    std::string name;
    std::uint16_t score;
    std::array<std::string, 2> tags;

    bool operator==(const Player&) const = default;
};

struct [[=bento::big_endian]] BigMessage {
    std::string text;
    std::uint16_t id;

    bool operator==(const BigMessage&) const = default;
};

struct [[=bento::big_endian]] Team {
    std::vector<Player> players;
    std::vector<std::vector<std::uint16_t>> rounds;
    std::vector<Side> sides;
    std::vector<Location> locations;
    std::uint16_t id;

    bool operator==(const Team&) const = default;
};

static_assert(sizeof(User) == 8);
static_assert(bento::wire_size<User>() == 7);
static_assert(bento::wire_size<Person>() == 7);
static_assert(bento::wire_size<Packet>() == 8);
static_assert(bento::wire_size<Reading>() == 12);
static_assert(bento::wire_size<Numbers>() == 30);
static_assert(bento::wire_size<std::uint32_t>() == 4);
static_assert(bento::wire_size<bool>() == 1);
static_assert(bento::wire_size<Side>() == 1);
static_assert(bento::wire_size<Status>() == 4);
static_assert(bento::wire_size<Level>() == 4);
static_assert(bento::wire_size<Order>() == 11);
static_assert(bento::wire_size<Stock>() == 8);
static_assert(bento::wire_size<Grid>() == 18);
static_assert(bento::wire_size<std::array<std::uint32_t, 0>>() == 0);

static_assert(bento::detail::is_fixed_size<bool>());
static_assert(bento::detail::is_fixed_size<Order>());
static_assert(bento::detail::is_fixed_size<Grid>());
static_assert(!bento::detail::is_fixed_size<std::string>());
static_assert(!bento::detail::is_fixed_size<Player>());
static_assert(!bento::detail::is_fixed_size<std::array<Player, 2>>());
static_assert(!bento::detail::is_fixed_size<std::vector<std::uint16_t>>());
static_assert(!bento::detail::is_fixed_size<Team>());

static_assert(std::is_same_v<decltype(bento::encode(User{})), std::array<std::byte, 7>>);
static_assert(std::is_same_v<decltype(bento::encode(Player{})), std::vector<std::byte>>);

int failures = 0;

void check(bool passed, std::string_view name) {
    if (!passed) {
        std::println("FAILED: {}", name);
        ++failures;
    }
}

template<typename... Values>
std::array<std::byte, sizeof...(Values)> make_bytes(Values... values) {
    return {static_cast<std::byte>(values)...};
}

template<typename T>
void check_error(std::span<const std::byte> bytes, bento::error expected, std::string_view name) {
    std::expected<T, bento::error> decoded = bento::decode<T>(bytes);
    check(!decoded.has_value() && decoded.error() == expected, name);
}

template<typename T, std::size_t N>
void check_layout(const T& obj, const std::array<std::byte, N>& bytes, std::string_view name) {
    check(bento::wire_size(obj) == N, std::format("{}: wire size", name));
    check(std::ranges::equal(bento::encode(obj), bytes), std::format("{}: encode", name));

    std::expected<T, bento::error> decoded = bento::decode<T>(bytes);
    check(decoded.has_value() && *decoded == obj, std::format("{}: decode", name));

    for (std::size_t size = 0; size < N; ++size) {
        check_error<T>(std::span(bytes).first(size), bento::error::input_too_short,
                       std::format("{}: {} bytes is too short", name, size));
    }
}

void test_numbers() {
    check_layout(std::uint32_t{1000}, make_bytes(0xE8, 0x03, 0x00, 0x00), "uint32");
    check_layout(std::int16_t{-2}, make_bytes(0xFE, 0xFF), "int16");
    check_layout(true, make_bytes(1), "true");
    check_layout(false, make_bytes(0), "false");

    Numbers lowest{
        0,
        std::numeric_limits<std::int8_t>::min(),
        0,
        std::numeric_limits<std::int16_t>::min(),
        0,
        std::numeric_limits<std::int32_t>::min(),
        0,
        std::numeric_limits<std::int64_t>::min(),
    };
    Numbers highest{
        std::numeric_limits<std::uint8_t>::max(),
        std::numeric_limits<std::int8_t>::max(),
        std::numeric_limits<std::uint16_t>::max(),
        std::numeric_limits<std::int16_t>::max(),
        std::numeric_limits<std::uint32_t>::max(),
        std::numeric_limits<std::int32_t>::max(),
        std::numeric_limits<std::uint64_t>::max(),
        std::numeric_limits<std::int64_t>::max(),
    };
    check(bento::decode<Numbers>(bento::encode(lowest)) == lowest, "lowest values: round trip");
    check(bento::decode<Numbers>(bento::encode(highest)) == highest, "highest values: round trip");
}

void test_structs() {
    check_layout(User{1000, true, 30}, make_bytes(0xE8, 0x03, 0, 0, 1, 30, 0), "User");
    check_layout(Person{{1000, true}, 30}, make_bytes(0xE8, 0x03, 0, 0, 1, 30, 0), "Person");
}

void test_byte_order() {
    check_layout(BigUser{1000, true, 30}, make_bytes(0, 0, 0x03, 0xE8, 1, 0, 30), "BigUser");
    check_layout(Packet{1, {2, 3}, {4}}, make_bytes(0, 1, 2, 0, 3, 0, 0, 4), "Packet");
    check_layout(Battery{4}, make_bytes(4, 0), "Battery");
}

void test_floating_point() {
    check_layout(Reading{1.0f, -2.5},
                 make_bytes(0, 0, 0x80, 0x3F, 0, 0, 0, 0, 0, 0, 0x04, 0xC0), "Reading");
    check_layout(BigReading{1.0f, -2.5},
                 make_bytes(0x3F, 0x80, 0, 0, 0xC0, 0x04, 0, 0, 0, 0, 0, 0), "BigReading");
}

void test_enums() {
    check_layout(Side::sell, make_bytes(2), "Side");
    check_layout(Status::closed, make_bytes(2, 0, 0, 0), "Status");
    check_layout(low, make_bytes(0xFF, 0xFF, 0xFF, 0xFF), "Level");
    check_layout(Order{1, Side::buy, Status::closed, high},
                 make_bytes(0, 1, 1, 0, 0, 0, 2, 0, 0, 0, 1), "Order");

    for (int value = 0; value < 256; ++value) {
        if (value != 1 && value != 2) {
            check_error<Side>(make_bytes(value), bento::error::invalid_input,
                              std::format("Side: {} is unknown", value));
        }
    }

    check_error<Status>(make_bytes(3, 0, 0, 0), bento::error::invalid_input,
                        "Status: unknown value");
    check_error<Level>(make_bytes(0, 0, 0, 0), bento::error::invalid_input,
                       "Level: unknown value");
    check_error<Status>(make_bytes(1, 0, 0), bento::error::input_too_short,
                        "Status: too short");
}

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
        check_error<Grid>(std::span(bytes).first(size), bento::error::input_too_short,
                          std::format("Grid: {} bytes is too short", size));
    }

    check_error<std::array<bool, 3>>(make_bytes(1, 0, 7), bento::error::invalid_input,
                                     "array: invalid bool");
    check_error<std::array<Side, 2>>(make_bytes(1, 9), bento::error::invalid_input,
                                     "array: unknown enum value");
}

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
                             bento::error::input_too_short, "string: huge length");
}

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
                                            bento::error::input_too_short,
                                            "vector: huge count");
    check_error<std::vector<std::uint16_t>>(make_bytes(2, 0, 0, 0, 1, 0),
                                            bento::error::input_too_short,
                                            "vector: missing element");
    check_error<std::vector<Side>>(make_bytes(2, 0, 0, 0, 1, 9), bento::error::invalid_input,
                                   "vector: unknown enum value");
}

void test_input_size() {
    std::array<std::byte, 8> bytes = bento::encode(Packet{1, {2, 3}, {4}});

    for (std::size_t size = 0; size < bytes.size(); ++size) {
        check_error<Packet>(std::span(bytes).first(size), bento::error::input_too_short,
                            std::format("Packet: {} bytes is too short", size));
    }

    std::array<std::byte, 3> longer = make_bytes(4, 0, 0xFF);
    check(bento::decode<Battery>(longer) == Battery{4}, "extra bytes are ignored");
}

void test_invalid_bool() {
    for (int value = 2; value < 256; ++value) {
        check_error<bool>(make_bytes(value), bento::error::invalid_input,
                          std::format("bool: {} is invalid", value));
    }

    check_error<User>(make_bytes(0, 0, 0, 0, 7, 0, 0), bento::error::invalid_input,
                      "User: invalid bool");
    check_error<Person>(make_bytes(0, 0, 0, 0, 7, 0, 0), bento::error::invalid_input,
                        "Person: invalid nested bool");
}

int main() {
    test_numbers();
    test_structs();
    test_byte_order();
    test_floating_point();
    test_enums();
    test_arrays();
    test_strings();
    test_vectors();
    test_input_size();
    test_invalid_bool();

    if (failures > 0) {
        std::println("{} checks failed", failures);
        return 1;
    }

    std::println("all tests passed");
    return 0;
}
