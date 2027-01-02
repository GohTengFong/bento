# Handle several message types

Network connections and files often carry more than one kind of message. Each message starts with an ID that says which kind it is.

List the kinds in a `std::variant`, and bento reads the ID, picks the matching struct and unpacks into it.

## Declare the messages

Give each struct its ID with `bento::id`, then list them:

```cpp
enum class MessageType : std::uint8_t {
    move = 1,
    chat = 2,
};

struct [[=bento::id(MessageType::move)]] Move {
    std::uint16_t x;
    std::uint16_t y;
};

struct [[=bento::id(MessageType::chat)]] Chat {
    std::string text;
};

using Message = std::variant<Move, Chat>;
```

## Pack

```cpp
std::expected<std::vector<std::byte>, bento::error> bytes = bento::pack(Message{Move{3, 4}});
```

The ID is written first, then the message:

| Message | Packed |
|---|---|
| `Move{3, 4}` | `01` `03 00 04 00` |
| `Chat{"hi"}` | `02` `02 00 00 00 68 69` |

Pack a `Message`, not a `Move`. `bento::pack(Move{3, 4})` writes the fields without the ID.

## Unpack

```cpp
if (!bytes) {
    return;
}

auto message = bento::unpack<Message>(*bytes);
if (!message) {
    return;
}
```

An ID that is not in the list gives `bento::error::invalid_value`.

To use the message, write one function for each kind, and let `std::visit` call the right one:

```cpp
void handle(const Move& move) {
    std::println("moved to {}, {}", move.x, move.y);
}

void handle(const Chat& chat) {
    std::println("says {}", chat.text);
}

std::visit([](const auto& content) { handle(content); }, *message);
```

If you add a message to the list and forget its `handle` function, your code does not compile.

To check for one kind only, use `std::get_if`:

```cpp
if (const Chat* chat = std::get_if<Chat>(&*message)) {
    std::println("says {}", chat->text);
}
```

## Several messages in one packet

A `Message` works anywhere other types do, so a packet can hold a list of different kinds:

```cpp
struct Packet {
    std::uint32_t sequence;
    std::vector<Message> messages;
};
```

## Read a stream of messages

Messages often arrive back to back, with nothing saying how many there are:

```
01 03 00 04 00 | 02 02 00 00 00 68 69 | 01 05 00 06 00
Move{3, 4}     | Chat{"hi"}           | Move{5, 6}
```

`unpack_to` returns how many bytes it used, so you can move on to the next message.

**Without a variant**, you read the ID and pick the struct yourself:

```cpp
while (!input.empty()) {
    auto type = static_cast<MessageType>(input[0]);
    input = input.subspan(1);

    switch (type) {
        case MessageType::move: {
            Move move;
            std::expected<std::size_t, bento::error> size = bento::unpack_to(input, move);
            if (!size) {
                return;
            }

            handle(move);
            input = input.subspan(*size);
            break;
        }
        case MessageType::chat: {
            Chat chat;
            std::expected<std::size_t, bento::error> size = bento::unpack_to(input, chat);
            if (!size) {
                return;
            }

            handle(chat);
            input = input.subspan(*size);
            break;
        }
        default:
            return;
    }
}
```

**With a variant**, bento does both:

```cpp
while (!input.empty()) {
    Message message;
    std::expected<std::size_t, bento::error> size = bento::unpack_to(input, message);
    if (!size) {
        return;
    }

    std::visit([](const auto& content) { handle(content); }, message);
    input = input.subspan(*size);
}
```

This loop stays the same however many kinds of message you add.

If `unpack_to` fails, the error tells you why:

| Error | Meaning | What to do |
|---|---|---|
| `input_too_small` | The last message is incomplete | Keep the remaining bytes until more arrive |
| `invalid_value` | The ID is not in the list, or a value is invalid | Stop, because bento cannot tell where the next message starts |

## IDs

An ID can be an enum, a letter or a number, and is packed in its own size and byte order:

| ID | Size |
|---|---|
| `bento::id('A')` | 1 byte |
| `bento::id(MessageType::move)` | The size of the enum, 1 byte here |
| `bento::id(std::uint16_t{7})` | 2 bytes |
| `bento::id(7)` | 4 bytes, because `7` is an `int` |

All the structs in one `std::variant` need an ID of the same type, and no two can share an ID. Breaking either rule is a compile error.

## Without IDs

If none of the types have an ID, bento writes the position in the list as 1 byte:

```cpp
std::variant<bool, std::string> setting = "dark";
```

`bool` is `00` and `std::string` is `01`, so this packs to `01` `04 00 00 00 64 61 72 6B`.

Add new types at the end of the list. Reordering them changes what existing bytes mean.

Implicit IDs occupy one byte. For more than 256 alternatives, give each one a unique explicit ID using a sufficiently wide type.

## Where this is useful

| Use | Messages |
|---|---|
| Games | move, shoot, chat |
| Chat apps | join, send, leave |
| Your own servers | login, get user, error |
| Market data | add order, delete order, trade |
| Saved files | sections of different types, undo history |
