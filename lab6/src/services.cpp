#include "services.hpp"
#include <algorithm>
#include <iterator>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <utility>

namespace Aviation {
    namespace {
        Money add_amount(Money sum, Money amount) {
            if (amount < 0 || sum > std::numeric_limits<Money>::max() - amount) {
                throw std::overflow_error("Total price overflow");
            }
            return sum + amount;
        }
    }
    QueryService::QueryService(const ReadRepository& repository) : repository_(repository) {}
    std::vector<Direction> QueryService::directions() const { return repository_.directions(); }
    std::vector<Flight> QueryService::flights() const { return repository_.flights(); }
    std::optional<Direction> QueryService::direction(Id id) const {
        const auto* value = repository_.direction(id);
        return value ? std::optional<Direction>(*value) : std::nullopt;
    }
    std::optional<Flight> QueryService::flight(Id id) const {
        const auto* value = repository_.flight(id);
        return value ? std::optional<Flight>(*value) : std::nullopt;
    }
    TicketView QueryService::view(const Ticket& ticket) const {
        const auto& data = ticket.data();
        const auto* flight_value = repository_.flight(data.flight_id);
        if (!flight_value) { throw std::logic_error("Ticket references a missing flight"); }
        const auto* direction_value = repository_.direction(flight_value->direction_id);
        if (!direction_value) { throw std::logic_error("Flight references a missing direction"); }
        const auto price = ticket.price(flight_value->base_price);
        if (price <= 0) { throw std::logic_error("Ticket price must be positive"); }
        return {data.id, data.flight_id, direction_value->id, direction_value->origin,
                direction_value->destination, flight_value->code, data.passenger,
                std::string(ticket.class_name()), price, ticket.baggage_kg(), ticket.refundable()};
    }
    std::optional<TicketView> QueryService::ticket(Id id) const {
        const auto* value = repository_.ticket(id);
        return value ? std::optional<TicketView>(view(*value)) : std::nullopt;
    }
    std::vector<TicketView> QueryService::select(const TicketCriterion& criterion) const {
        const auto source = repository_.tickets();
        std::vector<TicketView> views;
        views.reserve(source.size());
        std::transform(source.begin(), source.end(), std::back_inserter(views),
                       [this](const Ticket* value) { return view(*value); });
        std::vector<TicketView> result;
        std::copy_if(views.begin(), views.end(), std::back_inserter(result),
                     [&criterion](const TicketView& value) { return criterion.matches(value); });
        return result;
    }
    std::size_t QueryService::count(const TicketCriterion& criterion) const {
        const auto values = select(criterion);
        return values.size();
    }
    Money QueryService::total(const TicketCriterion& criterion) const {
        const auto values = select(criterion);
        return std::accumulate(values.begin(), values.end(), Money{0},
                               [](Money sum, const TicketView& value) { return add_amount(sum, value.price); });
    }
    std::optional<long double> QueryService::average(const TicketCriterion& criterion) const {
        const auto values = select(criterion);
        if (values.empty()) { return std::nullopt; }
        const auto sum = std::accumulate(values.begin(), values.end(), Money{0},
                                        [](Money current, const TicketView& value) { return add_amount(current, value.price); });
        return static_cast<long double>(sum) / values.size();
    }
    std::vector<TicketView> QueryService::top(const TicketCriterion& criterion, std::size_t number) const {
        auto values = select(criterion);
        number = std::min(number, values.size());
        std::partial_sort(values.begin(), values.begin() + static_cast<std::ptrdiff_t>(number), values.end(),
                          [](const TicketView& a, const TicketView& b) {
                              return a.price != b.price ? a.price > b.price : a.id < b.id;
                          });
        values.resize(number);
        return values;
    }

    CommandService::CommandService(WriteRepository& repository, const Queries& queries, const TicketTypes& types)
        : repository_(repository), queries_(queries), types_(types) {}
    void CommandService::validate_direction(const Direction& value) {
        if (value.id <= 0 || value.origin.empty() || value.destination.empty() || value.origin == value.destination) {
            throw std::invalid_argument("Direction requires a positive ID and two different nonempty cities");
        }
    }
    void CommandService::validate_flight(const Flight& value) const {
        if (value.id <= 0 || !repository_.direction(value.direction_id) || value.code.empty() ||
            value.capacity <= 0 || value.base_price <= 0 || value.base_price > maximum_base_price) {
            throw std::invalid_argument("Invalid flight or missing direction");
        }
        const auto tickets = repository_.tickets();
        const auto occupied = std::count_if(tickets.begin(), tickets.end(), [&value](const Ticket* ticket) {
            return ticket->data().flight_id == value.id;
        });
        if (occupied > value.capacity) { throw std::invalid_argument("Capacity is below the number of booked tickets"); }
        for (const auto* ticket : tickets) {
            if (ticket->data().flight_id == value.id && ticket->price(value.base_price) <= 0) {
                throw std::invalid_argument("Ticket pricing rejected the updated base price");
            }
        }
    }
    void CommandService::create_direction(Direction value) {
        validate_direction(value);
        if (repository_.direction(value.id)) { throw std::invalid_argument("Duplicate direction ID"); }
        repository_.put_direction(std::move(value));
    }
    void CommandService::update_direction(Direction value) {
        validate_direction(value);
        if (!repository_.direction(value.id)) { throw std::invalid_argument("Direction not found"); }
        repository_.put_direction(std::move(value));
    }
    bool CommandService::erase_direction(Id id) {
        const auto flights = repository_.flights();
        if (std::any_of(flights.begin(), flights.end(), [id](const Flight& value) { return value.direction_id == id; })) {
            throw std::invalid_argument("Delete dependent flights first");
        }
        return repository_.erase_direction(id);
    }
    void CommandService::create_flight(Flight value) {
        if (repository_.flight(value.id)) { throw std::invalid_argument("Duplicate flight ID"); }
        validate_flight(value);
        repository_.put_flight(std::move(value));
    }
    void CommandService::update_flight(Flight value) {
        if (!repository_.flight(value.id)) { throw std::invalid_argument("Flight not found"); }
        validate_flight(value);
        repository_.put_flight(std::move(value));
    }
    bool CommandService::erase_flight(Id id) {
        const auto tickets = repository_.tickets();
        if (std::any_of(tickets.begin(), tickets.end(), [id](const Ticket* value) { return value->data().flight_id == id; })) {
            throw std::invalid_argument("Delete dependent tickets first");
        }
        return repository_.erase_flight(id);
    }
    void CommandService::save_ticket(TicketData data, const std::string& type, bool updating) {
        const auto exists = repository_.ticket(data.id) != nullptr;
        if (exists != updating) { throw std::invalid_argument(updating ? "Ticket not found" : "Duplicate ticket ID"); }
        const auto* flight_value = repository_.flight(data.flight_id);
        if (!flight_value) { throw std::invalid_argument("Flight not found"); }
        const auto tickets = repository_.tickets();
        const auto occupied = std::count_if(tickets.begin(), tickets.end(), [&data](const Ticket* value) {
            return value->data().flight_id == data.flight_id && value->data().id != data.id;
        });
        if (occupied >= flight_value->capacity) { throw std::invalid_argument("Flight is full"); }
        auto ticket = types_.create(type, std::move(data));
        if (ticket->price(flight_value->base_price) <= 0 || ticket->baggage_kg() < 0 || ticket->class_name().empty()) {
            throw std::invalid_argument("Invalid ticket behavior");
        }
        repository_.put_ticket(std::move(ticket));
    }
    void CommandService::create_ticket(TicketData data, const std::string& type) { save_ticket(std::move(data), type, false); }
    void CommandService::update_ticket(TicketData data, const std::string& type) { save_ticket(std::move(data), type, true); }
    bool CommandService::erase_ticket(Id id) { return repository_.erase_ticket(id); }
    std::size_t CommandService::erase_matching(const TicketCriterion& criterion) {
        const auto selected = queries_.select(criterion); // Snapshot before mutation.
        return static_cast<std::size_t>(std::count_if(selected.begin(), selected.end(), [this](const TicketView& value) {
            return repository_.erase_ticket(value.id);
        }));
    }
}
