#include <bento/bento.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <format>
#include <limits>
#include <print>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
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

enum class UserId : std::uint16_t {};

struct [[=bento::big_endian]] RawData {
    std::byte flags;
    std::array<std::byte, 3> reserved;
    std::vector<std::byte> payload;
    UserId user_id;

    bool operator==(const RawData&) const = default;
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

struct Login {
    [[=bento::length<std::uint8_t>]] std::string user;
    std::string bio;

    bool operator==(const Login&) const = default;
};

struct [[=bento::big_endian]] Message {
    [[=bento::length<std::uint16_t>]] std::string title;
    [[=bento::length<std::uint8_t>]] std::vector<std::uint16_t> scores;
    [[=bento::length<std::uint8_t>]] std::vector<std::string> tags;
    [[=bento::length<std::uint64_t>]] std::string body;
    Login login;

    bool operator==(const Message&) const = default;
};

class DateRange {
public:
    DateRange() = default;
    DateRange(std::int32_t start, std::int32_t end) : start_(start), end_(end) {}

    std::int32_t start() const { return start_; }
    std::int32_t end() const { return end_; }

    bool operator==(const DateRange&) const = default;

private:
    std::int32_t start_ = 0;
    std::int32_t end_ = 0;
};

struct DateRangeData {
    std::int32_t start;
    std::int32_t end;
};

template<>
struct bento::converter<DateRange> {
    static DateRangeData to_data(const DateRange& range) {
        return {range.start(), range.end()};
    }

    static std::expected<DateRange, bento::error> from_data(const DateRangeData& data) {
        if (data.start > data.end) {
            return std::unexpected(bento::error::invalid_value);
        }

        return DateRange(data.start, data.end);
    }
};

class Username {
public:
    Username() = default;
    explicit Username(std::string text) : text_(std::move(text)) {}

    const std::string& text() const { return text_; }

    bool operator==(const Username&) const = default;

private:
    std::string text_;
};

struct UsernameData {
    [[=bento::length<std::uint8_t>]] std::string text;
};

template<>
struct bento::converter<Username> {
    static UsernameData to_data(const Username& username) {
        return {username.text()};
    }

    static std::expected<Username, bento::error> from_data(const UsernameData& data) {
        return Username(data.text);
    }
};

struct [[=bento::big_endian]] Booking {
    std::uint16_t id;
    DateRange dates;
    std::array<DateRange, 2> alternatives;
    std::vector<Username> guests;

    bool operator==(const Booking&) const = default;
};

static_assert(std::is_same_v<typename [:bento::detail::length_type_of<^^Login::user>():], std::uint8_t>);
static_assert(std::is_same_v<typename [:bento::detail::length_type_of<^^Login::bio>():], std::uint32_t>);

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

static_assert(bento::detail::has_converter_v<DateRange>);
static_assert(!bento::detail::has_converter_v<User>);
static_assert(std::is_same_v<bento::detail::converter_data_t<DateRange>, DateRangeData>);
static_assert(bento::detail::is_fixed_size<DateRange>());
static_assert(!bento::detail::is_fixed_size<Username>());
static_assert(bento::wire_size<DateRange>() == 8);

static_assert(std::is_same_v<decltype(bento::encode(User{})), std::array<std::byte, 7>>);
static_assert(std::is_same_v<decltype(bento::encode(Player{})),
                             std::expected<std::vector<std::byte>, bento::error>>);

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
std::vector<std::byte> encode_bytes(const T& value) {
    if constexpr (bento::detail::is_fixed_size<T>()) {
        return std::ranges::to<std::vector>(bento::encode(value));
    } else {
        return bento::encode(value).value_or(std::vector<std::byte>{});
    }
}

template<typename T>
void check_error(std::span<const std::byte> bytes, bento::error expected, std::string_view name) {
    std::expected<T, bento::error> decoded = bento::decode<T>(bytes);
    check(!decoded.has_value() && decoded.error() == expected, name);
}

template<typename T, std::size_t N>
void check_layout(const T& value, const std::array<std::byte, N>& bytes, std::string_view name) {
    check(bento::wire_size(value) == N, std::format("{}: wire size", name));
    check(std::ranges::equal(encode_bytes(value), bytes), std::format("{}: encode", name));

    std::expected<T, bento::error> decoded = bento::decode<T>(bytes);
    check(decoded.has_value() && *decoded == value, std::format("{}: decode", name));

    for (std::size_t size = 0; size < N; ++size) {
        check_error<T>(std::span(bytes).first(size), bento::error::input_too_small,
                       std::format("{}: {} bytes is too small", name, size));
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
            check_error<Side>(make_bytes(value), bento::error::invalid_value,
                              std::format("Side: {} is unknown", value));
        }
    }

    check_error<Status>(make_bytes(3, 0, 0, 0), bento::error::invalid_value,
                        "Status: unknown value");
    check_error<Level>(make_bytes(0, 0, 0, 0), bento::error::invalid_value,
                       "Level: unknown value");
    check_error<Status>(make_bytes(1, 0, 0), bento::error::input_too_small,
                        "Status: too short");
}

void test_enums_without_names() {
    check_layout(std::byte{200}, make_bytes(200), "std::byte");
    check_layout(UserId{1000}, make_bytes(0xE8, 0x03), "UserId");
    check_layout(RawData{std::byte{1}, {std::byte{2}, std::byte{3}, std::byte{4}},
                         {std::byte{0xFF}, std::byte{0}}, UserId{1000}},
                 make_bytes(1, 2, 3, 4, 0, 0, 0, 2, 0xFF, 0, 0x03, 0xE8), "RawData");

    for (int number = 0; number < 256; ++number) {
        check(bento::decode<std::byte>(make_bytes(number)) == static_cast<std::byte>(number),
              std::format("std::byte: {}", number));
    }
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
        check_error<Grid>(std::span(bytes).first(size), bento::error::input_too_small,
                          std::format("Grid: {} bytes is too small", size));
    }

    check_error<std::array<bool, 3>>(make_bytes(1, 0, 7), bento::error::invalid_value,
                                     "array: invalid bool");
    check_error<std::array<Side, 2>>(make_bytes(1, 9), bento::error::invalid_value,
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
                             bento::error::input_too_small, "string: huge length");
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
                                            bento::error::input_too_small,
                                            "vector: huge count");
    check_error<std::vector<std::uint16_t>>(make_bytes(2, 0, 0, 0, 1, 0),
                                            bento::error::input_too_small,
                                            "vector: missing element");
    check_error<std::vector<Side>>(make_bytes(2, 0, 0, 0, 1, 9), bento::error::invalid_value,
                                   "vector: unknown enum value");
}

void test_lengths() {
    check_layout(Login{"Ana", "hi"}, make_bytes(3, 'A', 'n', 'a', 2, 0, 0, 0, 'h', 'i'), "Login");
    check_layout(Login{}, make_bytes(0, 0, 0, 0, 0), "empty Login");

    check_layout(Message{"ok", {1, 2}, {"x"}, "!", {"Bo", ""}},
                 make_bytes(0, 2, 'o', 'k',
                            2, 0, 1, 0, 2,
                            1, 0, 0, 0, 1, 'x',
                            0, 0, 0, 0, 0, 0, 0, 1, '!',
                            2, 'B', 'o', 0, 0, 0, 0), "Message");

    Login longest{std::string(255, 'a'), ""};
    std::vector<std::byte> bytes = encode_bytes(longest);
    check(bytes.size() == 260, "longest Login: size");
    check(bytes[0] == std::byte{255}, "longest Login: length");
    check(bento::decode<Login>(bytes) == longest, "longest Login: round trip");

    check_error<Login>(make_bytes(4, 'A', 'n', 'a'), bento::error::input_too_small,
                       "Login: missing characters");
    check_error<Message>(make_bytes(0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, '!'),
                         bento::error::input_too_small, "Message: huge length");
}

template<typename T>
void check_length_too_large(const T& value, std::string_view name) {
    std::expected<std::vector<std::byte>, bento::error> encoded = bento::encode(value);
    check(!encoded.has_value() && encoded.error() == bento::error::length_too_large,
          std::format("{}: encode", name));

    std::vector<std::byte> output(bento::wire_size(value), std::byte{0xAA});
    std::expected<std::size_t, bento::error> written = bento::encode_to(value, output);
    check(!written.has_value() && written.error() == bento::error::length_too_large,
          std::format("{}: encode_to", name));
    check(std::ranges::count(output, std::byte{0xAA}) == std::ssize(output),
          std::format("{}: output is unchanged", name));
}

void test_length_too_large() {
    Login valid{std::string(255, 'a'), std::string(1000, 'b')};
    Login invalid{std::string(256, 'a'), ""};

    check(bento::decode<Login>(encode_bytes(valid)) == valid, "255 characters fit");
    check_length_too_large(invalid, "256 characters");
    check_length_too_large(std::vector<Login>{valid, invalid}, "inside a vector");
    check_length_too_large(std::array<Login, 2>{valid, invalid}, "inside an array");

    Message message{};
    message.scores.resize(255);
    check(bento::decode<Message>(encode_bytes(message)) == message, "255 elements fit");

    message.scores.resize(256);
    check_length_too_large(message, "256 elements");

    message.scores.clear();
    message.login = invalid;
    check_length_too_large(message, "inside a nested struct");
}

void test_converter() {
    check_layout(DateRange(3, 9), make_bytes(3, 0, 0, 0, 9, 0, 0, 0), "DateRange");
    check_layout(Username("Ana"), make_bytes(3, 'A', 'n', 'a'), "Username");
    check_layout(Booking{1, DateRange(3, 9), {DateRange(1, 2), DateRange(4, 5)},
                         {Username("Ana"), Username("")}},
                 make_bytes(0, 1,
                            0, 0, 0, 3, 0, 0, 0, 9,
                            0, 0, 0, 1, 0, 0, 0, 2, 0, 0, 0, 4, 0, 0, 0, 5,
                            0, 0, 0, 2, 3, 'A', 'n', 'a', 0), "Booking");

    check_error<DateRange>(make_bytes(9, 0, 0, 0, 3, 0, 0, 0), bento::error::invalid_value,
                           "DateRange: start after end");

    Booking unchanged{1, DateRange(3, 9), {}, {}};
    Booking booking = unchanged;
    std::array<std::byte, 30> invalid{};
    invalid[5] = std::byte{9};
    check(bento::decode_to(invalid, booking) == std::unexpected(bento::error::invalid_value),
          "Booking: start after end");
    check(booking == unchanged, "Booking: unchanged after an error");

    check(bento::encode(Username(std::string(255, 'a'))).has_value(), "Username: 255 characters fit");
    check_length_too_large(Username(std::string(256, 'a')), "Username: 256 characters");
    check_length_too_large(Booking{1, {}, {}, {Username(std::string(256, 'a'))}},
                           "Booking: 256 characters");
}

void test_encode_to() {
    Player player{"Ana", 10, {"x", ""}};
    std::vector<std::byte> bytes = encode_bytes(player);

    std::vector<std::byte> exact(bytes.size());
    check(bento::encode_to(player, exact) == bytes.size(), "encode_to: exact size");
    check(exact == bytes, "encode_to: exact bytes");

    std::vector<std::byte> larger(bytes.size() + 2, std::byte{0xAA});
    check(bento::encode_to(player, larger) == bytes.size(), "encode_to: larger buffer size");
    check(std::ranges::equal(std::span(larger).first(bytes.size()), bytes),
          "encode_to: larger buffer bytes");
    check(larger[bytes.size()] == std::byte{0xAA} && larger.back() == std::byte{0xAA},
          "encode_to: leaves the rest unchanged");

    for (std::size_t size = 0; size < bytes.size(); ++size) {
        std::vector<std::byte> small(size, std::byte{0xAA});
        std::expected<std::size_t, bento::error> written = bento::encode_to(player, small);
        check(!written.has_value() && written.error() == bento::error::output_too_small,
              std::format("encode_to: {} bytes is too small", size));
        check(std::ranges::count(small, std::byte{0xAA}) == std::ssize(small),
              std::format("encode_to: {} bytes is left unchanged", size));
    }
}

void test_decode_to() {
    Player player{"Ana", 10, {"x", ""}};
    std::vector<std::byte> bytes = encode_bytes(player);

    Player decoded{"old name", 99, {"old", "tags"}};
    check(bento::decode_to(bytes, decoded) == bytes.size(), "decode_to: size");
    check(decoded == player, "decode_to: value");

    Player original{"old name", 99, {"old", "tags"}};
    for (std::size_t size = 0; size < bytes.size(); ++size) {
        Player unchanged = original;
        std::expected<std::size_t, bento::error> read =
            bento::decode_to(std::span(bytes).first(size), unchanged);
        check(!read.has_value() && read.error() == bento::error::input_too_small,
              std::format("decode_to: {} bytes is too small", size));
        check(unchanged == original,
              std::format("decode_to: unchanged after {} bytes", size));
    }

    Order order{7, Side::buy, Status::active, low};
    check(bento::decode_to(make_bytes(0, 1, 9, 0, 0, 0, 1, 0, 0, 0, 1), order) ==
              std::unexpected(bento::error::invalid_value),
          "decode_to: unknown enum value");
    check(order == Order{7, Side::buy, Status::active, low}, "decode_to: unchanged enum");
}

void test_sequence() {
    Player player{"Ana", 10, {"x", ""}};
    BigUser user{1000, true, 30};
    std::vector<std::uint16_t> scores{1, 2, 3};

    std::array<std::byte, 64> buffer{};
    std::span<std::byte> out = buffer;
    std::size_t total = 0;

    auto append = [&](const auto& value) {
        std::expected<std::size_t, bento::error> written = bento::encode_to(value, out);
        check(written.has_value(), "sequence: encode_to");
        out = out.subspan(written.value_or(0));
        total += written.value_or(0);
    };
    append(player);
    append(user);
    append(scores);

    std::span<const std::byte> in = std::span(buffer).first(total);

    auto next = [&](auto& value) {
        std::expected<std::size_t, bento::error> read = bento::decode_to(in, value);
        check(read.has_value(), "sequence: decode_to");
        in = in.subspan(read.value_or(0));
    };
    Player decoded_player{};
    BigUser decoded_user{};
    std::vector<std::uint16_t> decoded_scores;
    next(decoded_player);
    next(decoded_user);
    next(decoded_scores);

    check(decoded_player == player, "sequence: first");
    check(decoded_user == user, "sequence: second");
    check(decoded_scores == scores, "sequence: third");
    check(in.empty(), "sequence: nothing left over");
}

void test_input_size() {
    std::array<std::byte, 8> bytes = bento::encode(Packet{1, {2, 3}, {4}});

    for (std::size_t size = 0; size < bytes.size(); ++size) {
        check_error<Packet>(std::span(bytes).first(size), bento::error::input_too_small,
                            std::format("Packet: {} bytes is too small", size));
    }

    std::array<std::byte, 3> longer = make_bytes(4, 0, 0xFF);
    check(bento::decode<Battery>(longer) == Battery{4}, "extra bytes are ignored");
}

void test_invalid_bool() {
    for (int value = 2; value < 256; ++value) {
        check_error<bool>(make_bytes(value), bento::error::invalid_value,
                          std::format("bool: {} is invalid", value));
    }

    check_error<User>(make_bytes(0, 0, 0, 0, 7, 0, 0), bento::error::invalid_value,
                      "User: invalid bool");
    check_error<Person>(make_bytes(0, 0, 0, 0, 7, 0, 0), bento::error::invalid_value,
                        "Person: invalid nested bool");
}

int main() {
    test_numbers();
    test_structs();
    test_byte_order();
    test_floating_point();
    test_enums();
    test_enums_without_names();
    test_arrays();
    test_strings();
    test_vectors();
    test_lengths();
    test_length_too_large();
    test_converter();
    test_encode_to();
    test_decode_to();
    test_sequence();
    test_input_size();
    test_invalid_bool();

    if (failures > 0) {
        std::println("{} checks failed", failures);
        return 1;
    }

    std::println("all tests passed");
    return 0;
}
