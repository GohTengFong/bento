# Use your own classes

bento can't see the private fields of a class. Write a `bento::recipe` to tell it which plain struct to use instead:

```cpp
class DateRange {
public:
    DateRange() = default;
    DateRange(std::int32_t start, std::int32_t end) : start_(start), end_(end) {}

    std::int32_t start() const { return start_; }
    std::int32_t end() const { return end_; }

private:
    std::int32_t start_ = 0;
    std::int32_t end_ = 0;
};

struct DateRangeData {
    std::int32_t start;
    std::int32_t end;
};

template<>
struct bento::recipe<DateRange> {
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
```

A recipe needs both functions:

| Function | Used when | Does |
|---|---|---|
| `to_data` | Packing | Turns your class into the plain struct |
| `from_data` | Unpacking | Turns the plain struct back into your class, or returns an error |

`DateRange` now works everywhere, including inside other structs, arrays and vectors:

```cpp
struct Booking {
    std::uint32_t id;
    DateRange dates;
};

std::expected<DateRange, bento::error> range =
    bento::unpack<DateRange>(bento::pack_fixed(DateRange(3, 9)));
```

- The plain struct is an ordinary bento struct, so it can use [annotations](annotations.md).
- To use the class as a field, in an array or as the first type in a `std::variant`, give it a default constructor.
