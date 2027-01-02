#include <bento/bento.hpp>

#include <cstdint>
#include <expected>

class Ticket {
public:
    explicit Ticket(std::uint16_t number) : number_(number) {}

    std::uint16_t number() const { return number_; }

private:
    std::uint16_t number_;
};

struct TicketData {
    std::uint16_t number;
};

template<>
struct bento::recipe<Ticket> {
    static TicketData to_data(const Ticket& ticket) { return {ticket.number()}; }

    static std::expected<Ticket, bento::error> from_data(const TicketData& data) {
        return Ticket(data.number);
    }
};

struct Booking {
    Ticket ticket;
};

auto booking = bento::unpack<Booking>({});
