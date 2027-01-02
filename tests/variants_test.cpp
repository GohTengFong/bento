#include "test_helpers.hpp"
#include "test_types.hpp"

#include <bento/bento.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <format>
#include <map>
#include <span>
#include <string>
#include <utility>
#include <variant>
#include <vector>

struct [[=bento::id('A')]] AddOrder {
    std::uint16_t price;

    bool operator==(const AddOrder&) const = default;
};

struct [[=bento::id('D'), =bento::little_endian]] DeleteOrder {
    std::uint16_t order;

    bool operator==(const DeleteOrder&) const = default;
};

using OrderMessage = std::variant<AddOrder, DeleteOrder>;

enum class MessageType : std::uint16_t {
    move = 7,
    chat = 8,
    leave = 9,
};

struct [[=bento::id(MessageType::move)]] Move {
    std::uint8_t x;

    bool operator==(const Move&) const = default;
};

struct [[=bento::id(MessageType::chat)]] Chat {
    [[=bento::length_type<std::uint8_t>]] std::string text;

    bool operator==(const Chat&) const = default;
};

struct [[=bento::id(MessageType::leave)]] Leave {
    bool operator==(const Leave&) const = default;
};

using GameMessage = std::variant<Move, Chat, Leave>;

struct [[=bento::big_endian]] Packet {
    std::uint32_t sequence;
    [[=bento::length_type<std::uint16_t>]] std::vector<OrderMessage> orders;
    [[=bento::padding_after<2>]] GameMessage message;
    std::uint8_t end;

    bool operator==(const Packet&) const = default;
};

static_assert(!bento::detail::has_fixed_wire_size<OrderMessage>());

void test_ids() {
    check_layout(OrderMessage{AddOrder{5}}, make_bytes('A', 5, 0), "AddOrder");
    check_layout(OrderMessage{DeleteOrder{6}}, make_bytes('D', 6, 0), "DeleteOrder");
    check_layout(GameMessage{Move{3}}, make_bytes(7, 0, 3), "Move");
    check_layout(GameMessage{Chat{"hi"}}, make_bytes(8, 0, 2, 'h', 'i'), "Chat");
    check_layout(GameMessage{Leave{}}, make_bytes(9, 0), "Leave");

    std::variant<DeleteOrder, AddOrder> reordered = AddOrder{5};
    check(pack_bytes(reordered) == pack_bytes(OrderMessage{AddOrder{5}}),
          "order of types does not change the bytes");
    check(pack_bytes(AddOrder{5}) == pack_bytes(std::uint16_t{5}), "no id outside a variant");
}

void test_positions() {
    using Setting = std::variant<bool, std::string, Location>;

    check_layout(Setting{true}, make_bytes(0, 1), "first type");
    check_layout(Setting{"a"}, make_bytes(1, 1, 0, 0, 0, 'a'), "second type");
    check_layout(Setting{Location{2, 3}}, make_bytes(2, 2, 0, 3, 0), "third type");
    check_layout(std::variant<std::uint8_t, std::uint8_t>{std::in_place_index<1>, 5},
                 make_bytes(1, 5), "same type twice");
    check_layout(std::variant<std::monostate, std::uint8_t>{}, make_bytes(0), "monostate");
}

void test_nested() {
    check_layout(Packet{1, {AddOrder{2}, DeleteOrder{3}, AddOrder{4}}, Chat{"hi"}, 5},
                 make_bytes(0, 0, 0, 1,
                            0, 3, 'A', 0, 2, 'D', 3, 0, 'A', 0, 4,
                            0, 8, 2, 'h', 'i', 0, 0,
                            5), "Packet");
    check_layout(std::map<std::uint8_t, OrderMessage>{{1, AddOrder{2}}},
                 make_bytes(1, 0, 0, 0, 1, 'A', 2, 0), "map of variants");
    check_layout(std::array<OrderMessage, 2>{AddOrder{1}, DeleteOrder{2}},
                 make_bytes('A', 1, 0, 'D', 2, 0), "array of variants");
    check_layout(std::variant<std::uint8_t, OrderMessage>{OrderMessage{AddOrder{1}}},
                 make_bytes(1, 'A', 1, 0), "variant in a variant");
}

void test_stream() {
    std::array<std::byte, 9> bytes = make_bytes(7, 0, 3, 8, 0, 1, 'a', 9, 0);
    std::span<const std::byte> input = bytes;
    std::vector<GameMessage> messages;

    while (!input.empty()) {
        GameMessage message;
        std::expected<std::size_t, bento::error> size = bento::unpack_to(input, message);
        if (!size) {
            break;
        }

        messages.push_back(message);
        input = input.subspan(*size);
    }

    check(input.empty(), "stream: every byte is used");
    check(messages == std::vector<GameMessage>{Move{3}, Chat{"a"}, Leave{}},
          "stream: every message is read");
}

void test_errors() {
    check_error<OrderMessage>(make_bytes('X', 5, 0), bento::error::invalid_value, "unknown letter");
    check_error<GameMessage>(make_bytes(1, 0, 3), bento::error::invalid_value, "unknown enum");
    check_error<std::variant<bool, std::uint8_t>>(make_bytes(2, 1), bento::error::invalid_value,
                                                  "unknown position");
    check_error<std::variant<bool, std::uint8_t>>(make_bytes(0, 2), bento::error::invalid_value,
                                                  "invalid value inside");
    check_length_too_large(GameMessage{Chat{std::string(256, 'a')}}, "text too long inside");

    std::vector<std::byte> bytes =
        pack_bytes(Packet{1, {AddOrder{2}, DeleteOrder{3}}, Chat{"hi"}, 5});
    for (std::size_t size = 0; size < bytes.size(); ++size) {
        check_error<Packet>(std::span(bytes).first(size), bento::error::input_too_small,
                            std::format("Packet: {} bytes is too small", size));
    }
}

int main() {
    test_ids();
    test_positions();
    test_nested();
    test_stream();
    test_errors();

    return report();
}
