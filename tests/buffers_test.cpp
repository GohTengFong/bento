#include "test_helpers.hpp"
#include "test_types.hpp"

#include <bento/bento.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <format>
#include <span>
#include <vector>

void test_pack_to() {
    Player player{"Ana", 10, {"x", ""}};
    std::vector<std::byte> bytes = pack_bytes(player);

    std::vector<std::byte> exact(bytes.size());
    check(bento::pack_to(player, exact) == bytes.size(), "pack_to: exact size");
    check(exact == bytes, "pack_to: exact bytes");

    std::vector<std::byte> larger(bytes.size() + 2, std::byte{0xAA});
    check(bento::pack_to(player, larger) == bytes.size(), "pack_to: larger buffer size");
    check(std::ranges::equal(std::span(larger).first(bytes.size()), bytes),
          "pack_to: larger buffer bytes");
    check(larger[bytes.size()] == std::byte{0xAA} && larger.back() == std::byte{0xAA},
          "pack_to: leaves the rest unchanged");

    for (std::size_t size = 0; size < bytes.size(); ++size) {
        std::vector<std::byte> small(size, std::byte{0xAA});
        std::expected<std::size_t, bento::error> written = bento::pack_to(player, small);
        check(!written.has_value() && written.error() == bento::error::output_too_small,
              std::format("pack_to: {} bytes is too small", size));
        check(std::ranges::count(small, std::byte{0xAA}) == std::ssize(small),
              std::format("pack_to: {} bytes is left unchanged", size));
    }
}

void test_unpack_to() {
    Player player{"Ana", 10, {"x", ""}};
    std::vector<std::byte> bytes = pack_bytes(player);

    Player unpacked{"old name", 99, {"old", "tags"}};
    check(bento::unpack_to(bytes, unpacked) == bytes.size(), "unpack_to: size");
    check(unpacked == player, "unpack_to: value");

    Player original{"old name", 99, {"old", "tags"}};
    for (std::size_t size = 0; size < bytes.size(); ++size) {
        Player unchanged = original;
        std::expected<std::size_t, bento::error> read =
            bento::unpack_to(std::span(bytes).first(size), unchanged);
        check(!read.has_value() && read.error() == bento::error::input_too_small,
              std::format("unpack_to: {} bytes is too small", size));
        check(unchanged == original,
              std::format("unpack_to: unchanged after {} bytes", size));
    }

    Order order{7, Side::buy, Status::active, low};
    check(bento::unpack_to(make_bytes(0, 1, 9, 0, 0, 0, 1, 0, 0, 0, 1), order) ==
              std::unexpected(bento::error::invalid_value),
          "unpack_to: unknown enum value");
    check(order == Order{7, Side::buy, Status::active, low}, "unpack_to: unchanged enum");
}

void test_sequence() {
    Player player{"Ana", 10, {"x", ""}};
    BigUser user{1000, true, 30};
    std::vector<std::uint16_t> scores{1, 2, 3};

    std::array<std::byte, 64> buffer{};
    std::span<std::byte> out = buffer;
    std::size_t total = 0;

    auto append = [&](const auto& value) {
        std::expected<std::size_t, bento::error> written = bento::pack_to(value, out);
        check(written.has_value(), "sequence: pack_to");
        out = out.subspan(written.value_or(0));
        total += written.value_or(0);
    };
    append(player);
    append(user);
    append(scores);

    std::span<const std::byte> in = std::span(buffer).first(total);

    auto next = [&](auto& value) {
        std::expected<std::size_t, bento::error> read = bento::unpack_to(in, value);
        check(read.has_value(), "sequence: unpack_to");
        in = in.subspan(read.value_or(0));
    };
    Player unpacked_player{};
    BigUser unpacked_user{};
    std::vector<std::uint16_t> unpacked_scores;
    next(unpacked_player);
    next(unpacked_user);
    next(unpacked_scores);

    check(unpacked_player == player, "sequence: first");
    check(unpacked_user == user, "sequence: second");
    check(unpacked_scores == scores, "sequence: third");
    check(in.empty(), "sequence: nothing left over");
}

int main() {
    test_pack_to();
    test_unpack_to();
    test_sequence();

    return report();
}
