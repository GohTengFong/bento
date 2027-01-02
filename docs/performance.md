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

### What it replaces

| Old code | Replaced by |
|---|---|
| The loop over elements in `write_to`, for arrays and for lists | `write_elements` |
| The loop over elements in `wire_size(value)`, if they have a fixed size | One multiplication |
| The loop over elements in `has_valid_lengths`, if they have a fixed size | Nothing, as the check is not needed |

`can_copy_wire_bytes` does not replace anything. It is a new check that `write_elements` uses.

This is the old loop, which was in `write_to` twice:

```cpp
for (const auto& element : value) {
    output = detail::write_to<ByteOrder>(element, output);
}

return output;
```

It is now one line in both places. The loop itself moved into `write_elements`, for elements that cannot be copied as they are:

```cpp
return detail::write_elements<ByteOrder>(value, output);
```

### Functions

**`can_copy_wire_bytes`** (new, `detail/traits.hpp`) is true if the bytes of a type in memory are already its packed bytes. Numbers in the other byte order need swapping, and a `bool` must be checked when it is read, so neither can be copied as it is.

```cpp
template<typename T, std::endian ByteOrder>
consteval bool can_copy_wire_bytes() {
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
                  detail::can_copy_wire_bytes<ElementType, ByteOrder>()) {
        return std::ranges::copy(std::as_bytes(std::span(elements)), output).out;
    } else {
        for (const auto& element : elements) {
            output = detail::write_to<ByteOrder>(element, output);
        }

        return output;
    }
}
```

| Changed function | Change |
|---|---|
| `write_to` | Uses `write_elements` for arrays, strings, vectors, sets and maps |
| `has_valid_lengths` | Skips the elements of a list if they have a fixed size |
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

### What it replaces

The old `read` had one branch each for `bool`, numbers and enums. All three are gone, and their work is split between checking and copying:

| Old part of `read` | Replaced by |
|---|---|
| The size check for numbers, which ran once per field | One size check for the whole type, in `read` |
| The check that a `bool` is 0 or 1 | `validate_bytes` |
| The loop that looks for an enum value | `validate_bytes` |
| `std::memcpy` and `swap_bytes` for numbers | `read_unchecked` |

`can_prevalidate` does not replace anything. It is a new check that decides if a type can be read this way.

This is the old branch for numbers, which ran for every field:

```cpp
if (input.size() < sizeof(T)) {
    return std::unexpected(error::input_too_small);
}

T number;
std::memcpy(&number, input.data(), sizeof(T));
input = input.subspan(sizeof(T));

if constexpr (ByteOrder != std::endian::native) {
    number = detail::swap_bytes(number);
}

return number;
```

This is the new branch, which runs once for the whole type:

```cpp
constexpr std::size_t size = bento::wire_size<T>();

if (input.size() < size) {
    return std::unexpected(error::input_too_small);
}

if (!detail::validate_bytes<ByteOrder, T>(input.data())) {
    return std::unexpected(error::invalid_value);
}

std::expected<T, error> value(std::in_place);
detail::read_unchecked<ByteOrder>(input.data(), *value);
input = input.subspan(size);

return value;
```

The branches of `read` for arrays, pairs and structs are still there, for types without a fixed size.

### Functions

All three are new, in `detail/read_unchecked.hpp`. They work as a team. Take this struct and the 7 bytes that arrive for it:

```cpp
struct User {
    std::uint32_t id;
    bool active;
    std::uint16_t age;
};
```

```
05 00 00 00 | 01     | 1E 00
id = 5      | active | age = 30
```

| Function | Question | For `User` |
|---|---|---|
| `can_prevalidate` | Can this type be copied in without checking each field? | Yes, it only holds numbers and a `bool` |
| `validate_bytes` | Are these bytes allowed? | Yes, `active` is 0 or 1 |
| `read_unchecked` | None, it copies the bytes | `id = 5`, `active = true`, `age = 30` |

Each one goes through numbers, enums, arrays, pairs and structs in the same way, so only the struct part is shown where a function is long.

**`can_prevalidate`** only looks at the type, so it is answered when compiling. It is true for numbers, enums, and the arrays, pairs and structs made from them.

It is not the same as `has_fixed_wire_size`. A class with a recipe can have a fixed size, but its `from_data` function can still reject the data, so it cannot simply be copied in.

**`validate_bytes`** checks the bytes without changing anything. Only two kinds of type can be invalid: a `bool` that is not 0 or 1, and an enum with a value that does not exist. Numbers accept any bytes.

Checking before reading means that a failed `unpack_to` leaves your object unchanged.

```cpp
template<std::endian ByteOrder, typename T>
bool validate_bytes(const std::byte* input) {
    ...

    template for (constexpr std::meta::info field : detail::fields<T>()) {
        using FieldType = [:std::meta::type_of(field):];

        if (!detail::validate_bytes<struct_byte_order, FieldType>(input)) {
            return false;
        }

        input += bento::wire_size<FieldType>() + detail::padding_size_of(field);
    }

    return true;
}
```

**`read_unchecked`** copies the bytes into the value. It does not check anything, so the size and the bytes must be checked first.

```cpp
template<std::endian ByteOrder, typename T>
void read_unchecked(const std::byte* input, T& value) {
    ...

    template for (constexpr std::meta::info field : detail::fields<T>()) {
        using FieldType = [:std::meta::type_of(field):];

        detail::read_unchecked<struct_byte_order>(input, value.[:field:]);
        input += bento::wire_size<FieldType>() + detail::padding_size_of(field);
    }
}
```

| Changed function | Change |
|---|---|
| `read` | Uses the three functions above for fixed-size types, in place of its own branches for numbers, `bool` and enums |

### One result is different

If the input for a fixed-size type is too short and also holds an invalid value, the error is now always `input_too_small`. Before, it was whichever came first.

## Step 3: read into the final value

### Problem

- Values were built in a temporary and then moved into place. A message in a list was moved into a variant, and then into the list.
- Vectors grew while reading, although the length was already known, so their elements kept moving to new memory.

### Before and after

| Unpack | Before | After | By hand |
|---|---|---|---|
| Struct with 3 fields | 7.1 | 1.0 | 0.5 |
| Vector of 10,000 `std::uint32_t` | 5,018 | 1,247 | 1,148 |
| Vector of structs | 5,504 | 850 | 752 |
| Vector of strings | 13,555 | 5,128 | 5,844 |
| Vector of variants | 11,602 | 2,704 | 5,529 |
| `std::set` | 41,643 | 20,925 | 18,283 |

### What it replaces

Most branches of `read` moved into `read_to`. They do the same work, but fill a value that already exists instead of returning a new one.

| Old part of `read` | Replaced by |
|---|---|
| The branches for fixed-size types, arrays, variants and structs | The same branches in `read_to` |
| The branch for pairs | `read_to`. The old branch is only used for pairs that cannot be read in place |
| The branch for strings | `read_elements` |
| The loops for vectors and sets | `read_elements`, which calls `append_element` if it has to go one at a time |
| The loop for maps | `append_element` |
| The temporary value in `unpack_to`, for fixed-size types | `read_to`, straight into your object |

`reserve_elements` and `can_read_in_place` do not replace anything. Before, no room was reserved, and every value was built in a temporary.

This is the old code for a field of a struct:

```cpp
std::expected<FieldType, error> field_value =
    detail::read<struct_byte_order, FieldType, FieldLengthType>(input);
if (!field_value) {
    return std::unexpected(field_value.error());
}

value.[:field:] = std::move(*field_value);
```

This is the new code, which has nothing to move:

```cpp
std::expected<void, error> result =
    detail::read_to<struct_byte_order, FieldLengthType>(input, value.[:field:]);
if (!result) {
    return result;
}
```

### Functions

All five are new, in `detail/read.hpp`.

**`read_to`** reads into a value that already exists. It has one branch for each kind of type, and is the main function of this step. This is the part for structs:

```cpp
template<std::endian ByteOrder, typename LengthType, typename T>
std::expected<void, error> read_to(std::span<const std::byte>& input, T& value) {
    ...

    template for (constexpr std::meta::info field : detail::fields<T>()) {
        using FieldLengthType = [:detail::length_type_of<field>():];

        std::expected<void, error> result =
            detail::read_to<struct_byte_order, FieldLengthType>(input, value.[:field:]);
        if (!result) {
            return result;
        }

        ...
    }

    return {};
}
```

**`read_elements`** reads the elements of a string, vector, set or map. It picks the fastest way that works: one copy, one size check, or one element at a time.

```cpp
template<std::endian ByteOrder, typename Range>
std::expected<void, error> read_elements(std::span<const std::byte>& input, Range& elements,
                                         std::size_t length) {
    using ElementType = typename Range::value_type;

    if constexpr (detail::is_string_v<Range>) {
        elements.assign(reinterpret_cast<const char*>(input.data()), length);
        input = input.subspan(length);
    } else if constexpr (std::ranges::contiguous_range<Range> &&
                         detail::can_prevalidate<ElementType>()) {
        constexpr std::size_t element_size = bento::wire_size<ElementType>();
        std::size_t size = length * element_size;

        if (input.size() < size) {
            return std::unexpected(error::input_too_small);
        }

        elements.resize(length);

        if constexpr (detail::can_copy_wire_bytes<ElementType, ByteOrder>()) {
            std::ranges::copy(input.first(size),
                              std::as_writable_bytes(std::span(elements)).data());
            input = input.subspan(size);
        } else {
            for (ElementType& element : elements) {
                if (!detail::validate_bytes<ByteOrder, ElementType>(input.data())) {
                    return std::unexpected(error::invalid_value);
                }

                detail::read_unchecked<ByteOrder>(input.data(), element);
                input = input.subspan(element_size);
            }
        }
    } else {
        elements.clear();
        detail::reserve_elements(elements, length, input.size());

        for (std::size_t i = 0; i < length; ++i) {
            std::expected<void, error> result = detail::append_element<ByteOrder>(input, elements);
            if (!result) {
                return result;
            }
        }
    }

    return {};
}
```

**`append_element`** reads one element and adds it to the end of a list. Adding at the end is also the fastest place for sets and maps when the data is sorted.

```cpp
template<std::endian ByteOrder, typename Range>
std::expected<void, error> append_element(std::span<const std::byte>& input, Range& elements) {
    using ElementType = typename Range::value_type;

    if constexpr (detail::is_map_v<Range>) {
        using KeyType = typename Range::key_type;
        using MappedType = typename Range::mapped_type;

        std::expected<KeyType, error> key = detail::read<ByteOrder, KeyType>(input);
        if (!key) {
            return std::unexpected(key.error());
        }

        std::expected<MappedType, error> mapped_value = detail::read<ByteOrder, MappedType>(input);
        if (!mapped_value) {
            return std::unexpected(mapped_value.error());
        }

        elements.insert_or_assign(elements.end(), std::move(*key), std::move(*mapped_value));

        return {};
    } else if constexpr (std::ranges::contiguous_range<Range> &&
                         detail::can_read_in_place<ElementType>()) {
        return detail::read_to<ByteOrder>(input, elements.emplace_back());
    } else {
        std::expected<ElementType, error> element = detail::read<ByteOrder, ElementType>(input);
        if (!element) {
            return std::unexpected(element.error());
        }

        elements.insert(elements.end(), std::move(*element));

        return {};
    }
}
```

**`reserve_elements`** makes room for a list before it is read. It never reserves more than the input could fill, so a fake length cannot use up your memory.

```cpp
template<typename Range>
void reserve_elements(Range& elements, std::size_t length, std::size_t input_size) {
    if constexpr (requires { elements.reserve(length); }) {
        std::size_t max_length = input_size / sizeof(typename Range::value_type);

        elements.reserve(std::min(length, max_length));
    }
}
```

**`can_read_in_place`** is true if a value can be created empty and filled in afterwards. A class without a default constructor cannot, so it is read on its own and then moved into the list.

```cpp
template<typename T>
consteval bool can_read_in_place() {
    return std::is_default_constructible_v<T> && std::is_move_assignable_v<T>;
}
```

| Changed function | Change |
|---|---|
| `read` | Creates an empty value and calls `read_to` |
| `unpack_to` | Reads fixed-size types straight into your object |

### How they fit together

```
unpack -> read -> read_to -> fixed size:  validate_bytes, then read_unchecked
                          -> list:        read_elements, then append_element
                          -> struct:      read_to for each field
```

## Read the code in this order

Packing:

1. `pack` in `bento.hpp` checks the lengths, finds the size and then writes.
2. `write_to` in `detail/write.hpp` has one branch for each kind of type.
3. `write_elements` and `can_copy_wire_bytes` copy a whole list at once.

Unpacking:

1. `unpack` and `unpack_to` in `bento.hpp` are the starting points.
2. `read` in `detail/read.hpp` creates an empty value and calls `read_to`.
3. `read_to` has one branch for each kind of type, like `write_to`.
4. `can_prevalidate`, `validate_bytes` and `read_unchecked` handle the first branch of `read_to`.
5. `read_elements` and `append_element` handle lists.

## All steps together

| | Pack before | Pack after | By hand | Unpack before | Unpack after | By hand |
|---|---|---|---|---|---|---|
| Struct with 3 fields | 0.8 | 0.8 | 0.5 | 11.4 | 1.0 | 0.5 |
| Struct with 10 fields | 1.5 | 1.8 | 1.2 | 9.9 | 2.7 | 1.6 |
| Struct with a string and a vector | 11.0 | 4.8 | 2.4 | 83.3 | 34.5 | 25.2 |
| String, 1,000 characters | 174 | 7.6 | 6.5 | 16.5 | 18.0 | 20.2 |
| Vector of 10,000 `std::uint32_t` | 1,840 | 891 | 821 | 5,248 | 1,247 | 1,148 |
| Vector of structs | 473 | 408 | 405 | 12,685 | 850 | 752 |
| Vector of pairs | 302 | 293 | 291 | 6,861 | 428 | 495 |
| Vector of strings | 1,915 | 1,844 | 1,110 | 14,993 | 5,128 | 5,844 |
| Vector of variants | 1,272 | 1,308 | 535 | 12,111 | 2,704 | 5,529 |
| `std::map` | 7,523 | 4,292 | 4,270 | 26,472 | 22,670 | 19,002 |
| `std::set` | 7,490 | 3,531 | 3,531 | 40,070 | 20,925 | 18,283 |
| One variant | 1.8 | 1.7 | 0.5 | 15.8 | 8.5 | 0.8 |

Packing variants and unpacking a single variant are still well behind code written by hand.

The packed bytes did not change in any step.
