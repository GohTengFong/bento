#pragma once

#include <bento/types.hpp>

#include <array>
#include <bit>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <map>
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
inline constexpr bool is_std_string_v = std::is_same_v<T, std::string>;

template<typename T>
inline constexpr bool is_std_array_v = false;

template<typename T, std::size_t N>
inline constexpr bool is_std_array_v<std::array<T, N>> = true;

template<typename T>
inline constexpr bool is_std_vector_v = false;

template<typename T>
inline constexpr bool is_std_vector_v<std::vector<T>> = true;

template<typename T>
inline constexpr bool is_std_pair_v = false;

template<typename First, typename Second>
inline constexpr bool is_std_pair_v<std::pair<First, Second>> = true;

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
inline constexpr bool has_length_v = detail::is_std_string_v<T> || detail::is_std_vector_v<T> ||
                                     detail::is_map_v<T> || detail::is_set_v<T>;

template<typename T>
inline constexpr bool is_std_variant_v = false;

template<typename... Types>
inline constexpr bool is_std_variant_v<std::variant<Types...>> = true;

template<typename T, std::endian ByteOrder>
consteval bool can_copy_bytes() {
    if constexpr (std::is_same_v<T, std::byte>) {
        return true;
    } else {
        return std::is_arithmetic_v<T> && !std::is_same_v<T, bool> &&
               (sizeof(T) == 1 || ByteOrder == std::endian::native);
    }
}

template<typename T>
inline constexpr bool has_recipe_v = requires { sizeof(recipe<T>); };

template<typename T>
using recipe_data_t = decltype(recipe<T>::to_data(std::declval<const T&>()));

template<typename T>
consteval bool is_valid_recipe() {
    constexpr bool has_to_data = requires(const T& value) { recipe<T>::to_data(value); };

    static_assert(has_to_data, "bento: recipe<T> needs a static to_data(const T&) function");

    if constexpr (has_to_data) {
        constexpr bool has_from_data = requires(const detail::recipe_data_t<T>& data) {
            { recipe<T>::from_data(data) } -> std::same_as<std::expected<T, error>>;
        };

        static_assert(has_from_data,
                      "bento: recipe<T> needs a static from_data(const Data&) function "
                      "that returns std::expected<T, bento::error>");
    }

    return true;
}

template<typename T>
using enum_integer_t =
    std::conditional_t<requires { T{0}; }, std::underlying_type_t<T>, std::int32_t>;

}
