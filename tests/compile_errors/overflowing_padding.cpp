#include <bento/bento.hpp>

#include <limits>

struct Record {
    [[=bento::padding_after<std::numeric_limits<std::size_t>::max()>]] std::byte tag;
};

constexpr auto size = bento::wire_size<Record>();
