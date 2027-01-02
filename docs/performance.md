# Performance

This page explains how bento copies data quickly. Each step lists the problem, the timings before and after, and the functions involved.

Times are in nanoseconds, so lower is better. Lists have 1,000 elements unless stated. "By hand" is the same work written with `memcpy`. Everything was measured with GCC 16.2 at `-O2` on a shared cloud machine, taking the best of four runs, so treat small differences as noise.

## Step 1: pack lists at once

### Problem

- Lists were written one element at a time. Packing 1,000 characters took 1,000 small writes, although the bytes were already next to each other in memory.
- Each list was walked three times: to check the lengths, to add up the size, and to write. The first two are not needed when every element has the same size.

### Before and after

| Pack | Before | After | By hand |
|---|---|---|---|
| String, 1,000 characters | 174 | 8.7 | 6.5 |
| Vector of 10,000 `std::uint32_t` | 1,840 | 769 | 821 |
| Struct with a string and a vector | 11.0 | 5.4 | 2.4 |
| `std::map` | 7,523 | 4,852 | 4,270 |
| `std::set` | 7,490 | 3,555 | 3,531 |

### Functions

**`can_copy_bytes`** (new, `detail/traits.hpp`) is true if the bytes of a type in memory are already its packed bytes. Numbers in the other byte order need swapping, and a `bool` must be checked when it is read, so neither can be copied as it is.

```cpp
template<typename T, std::endian ByteOrder>
consteval bool can_copy_bytes() {
    if constexpr (std::is_same_v<T, std::byte>) {
        return true;
    } else {
        return std::is_arithmetic_v<T> && !std::is_same_v<T, bool> &&
               (sizeof(T) == 1 || ByteOrder == std::endian::native);
    }
}
```

**`write_elements`** (new, `detail/write.hpp`) writes the elements of a list. It makes one copy if it can, and writes one element at a time if it cannot.

```cpp
template<std::endian ByteOrder, typename Range>
std::byte* write_elements(const Range& elements, std::byte* output) {
    using ElementType = std::ranges::range_value_t<Range>;

    if constexpr (std::ranges::contiguous_range<Range> &&
                  detail::can_copy_bytes<ElementType, ByteOrder>()) {
        return std::ranges::copy(std::as_bytes(std::span(elements)), output).out;
    } else {
        for (const auto& element : elements) {
            output = detail::write<ByteOrder>(element, output);
        }

        return output;
    }
}
```

| Changed function | Change |
|---|---|
| `write` | Uses `write_elements` for arrays, strings, vectors, sets and maps |
| `lengths_fit` | Skips the elements of a list if they have a fixed size |
| `wire_size(value)` | Multiplies the size of one element by their number if they have a fixed size |
