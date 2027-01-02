#pragma once

#include <bento/types.hpp>

#include <array>
#include <bit>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <map>
#include <meta>
#include <set>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <variant>
#include <vector>

namespace bento::detail {

template<typename T>
consteval std::string type_name() {
    return std::string(std::meta::display_string_of(^^T));
}

template<typename T>
inline constexpr bool is_string_v = std::is_same_v<T, std::string>;

template<typename T>
inline constexpr bool is_array_v = false;

template<typename T, std::size_t N>
inline constexpr bool is_array_v<std::array<T, N>> = true;

template<typename T>
inline constexpr bool is_vector_v = false;

template<typename T>
inline constexpr bool is_vector_v<std::vector<T>> = true;

template<typename T>
inline constexpr bool is_pair_v = false;

template<typename First, typename Second>
inline constexpr bool is_pair_v<std::pair<First, Second>> = true;

template<typename T>
inline constexpr bool is_map_v = false;

template<typename... Args>
inline constexpr bool is_map_v<std::map<Args...>> = true;

template<typename... Args>
inline constexpr bool is_map_v<std::unordered_map<Args...>> = true;

template<typename T>
inline constexpr bool is_set_v = false;

template<typename... Args>
inline constexpr bool is_set_v<std::set<Args...>> = true;

template<typename... Args>
inline constexpr bool is_set_v<std::unordered_set<Args...>> = true;

template<typename T>
inline constexpr bool is_length_prefixed_v =
    detail::is_string_v<T> || detail::is_vector_v<T> || detail::is_map_v<T> ||
    detail::is_set_v<T>;

template<std::endian ByteOrder>
inline constexpr bool is_native_byte_order_v = ByteOrder == std::endian::native;

// True only when copying the representation also preserves wire validation.
template<typename T, std::endian ByteOrder>
consteval bool can_copy_wire_bytes() {
    return (std::is_same_v<T, std::byte> ||
            (std::is_arithmetic_v<T> && !std::is_same_v<T, bool>)) &&
           (sizeof(T) == 1 || detail::is_native_byte_order_v<ByteOrder>);
}

template<typename T>
inline constexpr bool is_variant_v = false;

template<typename... Types>
inline constexpr bool is_variant_v<std::variant<Types...>> = true;

template<typename T>
using recipe_data_t = decltype(recipe<T>::to_data(std::declval<const T&>()));

template<typename T>
consteval bool is_valid_recipe() {
    constexpr bool has_to_data = requires(const T& value) { recipe<T>::to_data(value); };

    static_assert(has_to_data,
                  "bento: recipe<" + detail::type_name<T>() + "> needs a static to_data(const " +
                      detail::type_name<T>() + "&) function that returns the data to pack");

    if constexpr (has_to_data) {
        constexpr bool has_from_data = requires(const detail::recipe_data_t<T>& data) {
            { recipe<T>::from_data(data) } -> std::same_as<std::expected<T, error>>;
        };

        static_assert(has_from_data,
                      "bento: recipe<" + detail::type_name<T>() +
                          "> needs a static from_data(const " +
                          detail::type_name<detail::recipe_data_t<T>>() +
                          "&) function that returns std::expected<" + detail::type_name<T>() +
                          ", bento::error>");
    }

    return true;
}

template<typename T>
inline constexpr bool has_recipe_v = false;

template<typename T>
    requires requires { sizeof(recipe<T>); }
inline constexpr bool has_recipe_v<T> = detail::is_valid_recipe<T>();

template<typename T>
using enum_wire_type_t =
    std::conditional_t<requires { T{0}; }, std::underlying_type_t<T>, std::int32_t>;

}
