#include "domain.hpp"
#include <algorithm>
#include <charconv>
#include <limits>
#include <stdexcept>
#include <utility>

namespace Aviation {
    Money parse_money(std::string_view text) {
        const auto dot = text.find('.');
        const auto whole = text.substr(0, dot);
        const auto fraction = dot == std::string_view::npos ? std::string_view{} : text.substr(dot + 1);
        const auto digit = [](char ch) { return ch >= '0' && ch <= '9'; };
        if (whole.empty() || !std::all_of(whole.begin(), whole.end(), digit) ||
            (dot != std::string_view::npos && (fraction.empty() || fraction.size() > 2 ||
             !std::all_of(fraction.begin(), fraction.end(), digit)))) {
            throw std::invalid_argument("Use a nonnegative amount with at most two decimal places");
        }
        Money rubles = 0;
        const auto parsed = std::from_chars(whole.data(), whole.data() + whole.size(), rubles);
        Money kopecks = 0;
        if (!fraction.empty()) {
            kopecks = (fraction[0] - '0') * 10;
            if (fraction.size() == 2) { kopecks += fraction[1] - '0'; }
        }
        if (parsed.ec != std::errc{} || rubles > (std::numeric_limits<Money>::max() - kopecks) / 100) {
            throw std::out_of_range("Amount is too large");
        }
        return rubles * 100 + kopecks;
    }
    std::string format_money(Money money) {
        if (money < 0) { throw std::invalid_argument("Amount must be nonnegative"); }
        const auto cents = money % 100;
        return std::to_string(money / 100) + "." + (cents < 10 ? "0" : "") + std::to_string(cents);
    }
    Ticket::Ticket(TicketData data) : data_(std::move(data)) {
        if (data_.id <= 0 || data_.flight_id <= 0 || data_.passenger.empty()) {
            throw std::invalid_argument("Ticket IDs must be positive and passenger must be nonempty");
        }
    }
    const TicketData& Ticket::data() const noexcept { return data_; }
    std::string_view EconomyTicket::class_name() const noexcept { return "economy"; }
    Money EconomyTicket::price(Money base_price) const {
        if (base_price <= 0 || base_price > maximum_base_price) { throw std::invalid_argument("Invalid base price"); }
        return base_price;
    }
    int EconomyTicket::baggage_kg() const noexcept { return 10; }
    bool EconomyTicket::refundable() const noexcept { return false; }
    std::string_view BusinessTicket::class_name() const noexcept { return "business"; }
    Money BusinessTicket::price(Money base_price) const {
        if (base_price <= 0 || base_price > maximum_base_price) { throw std::invalid_argument("Invalid base price"); }
        return base_price * 2;
    }
    int BusinessTicket::baggage_kg() const noexcept { return 30; }
    bool BusinessTicket::refundable() const noexcept { return true; }
    bool AllTickets::matches(const TicketView&) const { return true; }
    ByDirection::ByDirection(Id direction_id) : direction_id_(direction_id) {
        if (direction_id <= 0) { throw std::invalid_argument("Direction ID must be positive"); }
    }
    bool ByDirection::matches(const TicketView& ticket) const { return ticket.direction_id == direction_id_; }
    ByPrice::ByPrice(Money minimum, Money maximum) : minimum_(minimum), maximum_(maximum) {
        if (minimum < 0 || maximum < minimum) { throw std::invalid_argument("Invalid price interval"); }
    }
    bool ByPrice::matches(const TicketView& ticket) const { return ticket.price >= minimum_ && ticket.price <= maximum_; }
    void AllOf::add(std::unique_ptr<TicketCriterion> criterion) {
        if (!criterion) { throw std::invalid_argument("Null criterion"); }
        criteria_.push_back(std::move(criterion));
    }
    bool AllOf::matches(const TicketView& ticket) const {
        return std::all_of(criteria_.begin(), criteria_.end(), [&ticket](const auto& criterion) {
            return criterion->matches(ticket);
        });
    }
    void TicketTypes::add(std::string key, std::string label, Factory factory) {
        if (key.empty() || label.empty() || !factory) { throw std::invalid_argument("Invalid ticket type registration"); }
        if (!entries_.emplace(std::move(key), Entry{std::move(label), std::move(factory)}).second) {
            throw std::invalid_argument("Duplicate ticket type");
        }
    }
    const std::map<std::string, TicketTypes::Entry>& TicketTypes::entries() const noexcept { return entries_; }
    std::unique_ptr<Ticket> TicketTypes::create(const std::string& key, TicketData data) const {
        const auto found = entries_.find(key);
        if (found == entries_.end()) { throw std::invalid_argument("Unknown ticket class"); }
        auto ticket = found->second.factory(data);
        if (!ticket || ticket->data().id != data.id || ticket->data().flight_id != data.flight_id ||
            ticket->data().passenger != data.passenger) { throw std::invalid_argument("Invalid ticket factory result"); }
        return ticket;
    }
}
