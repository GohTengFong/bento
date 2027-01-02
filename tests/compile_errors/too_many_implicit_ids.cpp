#include <bento/bento.hpp>

#include <utility>
#include <variant>

template<std::size_t... I>
auto messages(std::index_sequence<I...>)
    -> std::variant<std::integral_constant<std::size_t, I>...>;

using Messages = decltype(messages(std::make_index_sequence<257>{}));
static_assert(bento::detail::is_valid_variant<Messages>());
