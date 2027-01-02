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

## Step 2: check fixed-size types once

### Problem

Every field of a struct was read on its own: check the remaining size, wrap the value in a `std::expected`, check for an error, move the value into the struct. The size of a fixed-size struct is known when compiling, so one check is enough.

### Before and after

| Unpack | Before | After | By hand |
|---|---|---|---|
| Struct with 3 fields | 13.4 | 7.1 | 0.5 |
| Vector of structs | 10,863 | 5,504 | 752 |
| Vector of pairs | 6,494 | 1,351 | 495 |

The values are still built in a temporary and then moved. Step 3 removes that.

### Functions

All three are new, in `detail/read_fixed.hpp`. Each one goes through numbers, enums, arrays, pairs and structs in the same way, so only the struct part is shown where a function is long.

**`can_read_fixed`** is true for types that always have the same packed size: numbers, enums, and the arrays, pairs and structs made from them. Classes with a recipe are left out, because their `from_data` function can reject the data.

**`has_valid_bytes`** checks every `bool` and enum, without changing anything. Checking before reading means that a failed `unpack_to` leaves your object unchanged.

```cpp
template<std::endian ByteOrder, typename T>
bool has_valid_bytes(const std::byte* input) {
    ...

    template for (constexpr std::meta::info field : detail::fields<T>()) {
        using FieldType = [:std::meta::type_of(field):];

        if (!detail::has_valid_bytes<struct_byte_order, FieldType>(input)) {
            return false;
        }

        input += bento::wire_size<FieldType>() + detail::padding_size_of(field);
    }

    return true;
}
```

**`read_fixed`** copies the bytes into the value, with no checks.

```cpp
template<std::endian ByteOrder, typename T>
void read_fixed(const std::byte* input, T& value) {
    ...

    template for (constexpr std::meta::info field : detail::fields<T>()) {
        using FieldType = [:std::meta::type_of(field):];

        detail::read_fixed<struct_byte_order>(input, value.[:field:]);
        input += bento::wire_size<FieldType>() + detail::padding_size_of(field);
    }
}
```

| Changed function | Change |
|---|---|
| `read` | Uses the three functions above for fixed-size types, in place of its own branches for numbers, `bool` and enums |

### One result is different

If the input for a fixed-size type is too short and also holds an invalid value, the error is now always `input_too_small`. Before, it was whichever came first.
