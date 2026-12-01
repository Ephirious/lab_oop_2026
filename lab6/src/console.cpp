#include "console.hpp"
#include <algorithm>
#include <charconv>
#include <iomanip>
#include <istream>
#include <ostream>
#include <utility>

namespace Aviation {
    Input::Input(std::istream& in, std::ostream& out) : in_(in), out_(out) {}
    std::string Input::text(std::string_view prompt) {
        while (true) {
            out_ << prompt << ": ";
            std::string line;
            if (!std::getline(in_, line)) { throw EndOfInput(); }
            const auto first = line.find_first_not_of(" \t\r\n");
            if (first != std::string::npos) {
                const auto last = line.find_last_not_of(" \t\r\n");
                return line.substr(first, last - first + 1);
            }
            out_ << "Value must not be empty.\n";
        }
    }
    int Input::integer(std::string_view prompt, int minimum) {
        while (true) {
            const auto line = text(prompt);
            int value = 0;
            const auto [end, error] = std::from_chars(line.data(), line.data() + line.size(), value);
            if (error == std::errc{} && end == line.data() + line.size() && value >= minimum) { return value; }
            out_ << "Enter an integer >= " << minimum << ".\n";
        }
    }
    Money Input::money(std::string_view prompt) {
        while (true) {
            const auto line = text(prompt);
            try { return parse_money(line); }
            catch (const std::exception& error) { out_ << error.what() << '\n'; }
        }
    }
    void CriterionTypes::add(std::string key, std::string label, Factory factory) {
        if (key.empty() || label.empty() || !factory) { throw std::invalid_argument("Invalid criterion registration"); }
        if (!entries_.emplace(std::move(key), Entry{std::move(label), std::move(factory)}).second) {
            throw std::invalid_argument("Duplicate criterion");
        }
    }
    const std::map<std::string, CriterionTypes::Entry>& CriterionTypes::entries() const noexcept { return entries_; }
    std::unique_ptr<TicketCriterion> CriterionTypes::create(const std::string& key, Input& input) const {
        const auto found = entries_.find(key);
        if (found == entries_.end()) { throw std::invalid_argument("Unknown criterion"); }
        auto criterion = found->second.factory(input);
        if (!criterion) { throw std::invalid_argument("Null criterion factory result"); }
        return criterion;
    }
    Console::Console(Commands& commands, const Queries& queries, const TicketTypes& tickets,
                     const CriterionTypes& criteria, std::istream& in, std::ostream& out)
        : commands_(commands), queries_(queries), tickets_(tickets), criteria_(criteria), input_(in, out), out_(out) {}
    void Console::print_direction(const Direction& value) {
        out_ << value.id << ' ' << value.origin << " -> " << value.destination << '\n';
    }
    void Console::print_flight(const Flight& value) {
        out_ << value.id << ' ' << value.code << " direction=" << value.direction_id
             << " base=" << format_money(value.base_price) << " capacity=" << value.capacity << '\n';
    }
    void Console::print_ticket(const TicketView& value) {
        out_ << value.id << ' ' << value.passenger << ' ' << value.flight_code << ' '
             << value.origin << " -> " << value.destination << ' ' << value.ticket_class
             << " price=" << format_money(value.price) << " baggage=" << value.baggage_kg
             << "kg refundable=" << value.refundable << '\n';
    }
    void Console::print_tickets(const std::vector<TicketView>& values) {
        out_ << "Tickets: " << values.size() << '\n';
        std::for_each(values.begin(), values.end(), [this](const TicketView& value) { print_ticket(value); });
    }
    Direction Console::read_direction() {
        const auto id = input_.integer("Direction ID", 1);
        auto origin = input_.text("Origin city");
        auto destination = input_.text("Destination city");
        return {id, std::move(origin), std::move(destination)};
    }
    Flight Console::read_flight() {
        const auto id = input_.integer("Flight ID", 1);
        const auto direction_id = input_.integer("Direction ID", 1);
        auto code = input_.text("Flight code");
        const auto base_price = input_.money("Base price in rubles");
        const auto capacity = input_.integer("Seat capacity", 1);
        return {id, direction_id, std::move(code), base_price, capacity};
    }
    void Console::write_ticket(bool updating) {
        const auto id = input_.integer("Ticket ID", 1);
        const auto flight_id = input_.integer("Flight ID", 1);
        auto passenger = input_.text("Passenger");
        for (const auto& [key, entry] : tickets_.entries()) { out_ << key << ": " << entry.label << '\n'; }
        const auto type = input_.text("Ticket class key");
        if (updating) { commands_.update_ticket({id, flight_id, std::move(passenger)}, type); }
        else { commands_.create_ticket({id, flight_id, std::move(passenger)}, type); }
    }
    AllOf Console::read_criteria() {
        AllOf result;
        const auto count = input_.integer("Number of criteria combined with AND (0 = all)");
        for (int i = 0; i < count; ++i) {
            for (const auto& [key, entry] : criteria_.entries()) { out_ << key << ": " << entry.label << '\n'; }
            const auto key = input_.text("Criterion key");
            result.add(criteria_.create(key, input_));
        }
        return result;
    }
    void Console::execute(int action) {
        switch (action) {
        case 1: {
            const auto values = queries_.directions();
            std::for_each(values.begin(), values.end(), [this](const Direction& value) { print_direction(value); });
            break;
        }
        case 2: commands_.create_direction(read_direction()); break;
        case 3: {
            const auto value = queries_.direction(input_.integer("Direction ID", 1));
            if (value) { print_direction(*value); } else { out_ << "Not found\n"; }
            break;
        }
        case 4: commands_.update_direction(read_direction()); break;
        case 5: out_ << "Deleted: " << commands_.erase_direction(input_.integer("Direction ID", 1)) << '\n'; break;
        case 6: {
            const auto values = queries_.flights();
            std::for_each(values.begin(), values.end(), [this](const Flight& value) { print_flight(value); });
            break;
        }
        case 7: commands_.create_flight(read_flight()); break;
        case 8: {
            const auto value = queries_.flight(input_.integer("Flight ID", 1));
            if (value) { print_flight(*value); } else { out_ << "Not found\n"; }
            break;
        }
        case 9: commands_.update_flight(read_flight()); break;
        case 10: out_ << "Deleted: " << commands_.erase_flight(input_.integer("Flight ID", 1)) << '\n'; break;
        case 11: print_tickets(queries_.select(AllTickets())); break;
        case 12: write_ticket(false); break;
        case 13: {
            const auto value = queries_.ticket(input_.integer("Ticket ID", 1));
            if (value) { print_ticket(*value); } else { out_ << "Not found\n"; }
            break;
        }
        case 14: write_ticket(true); break;
        case 15: out_ << "Deleted: " << commands_.erase_ticket(input_.integer("Ticket ID", 1)) << '\n'; break;
        case 16: { const auto criteria = read_criteria(); print_tickets(queries_.select(criteria)); break; }
        case 17: { const auto criteria = read_criteria(); out_ << "Count: " << queries_.count(criteria) << '\n'; break; }
        case 18: {
            const auto criteria = read_criteria();
            out_ << "Total: " << format_money(queries_.total(criteria)) << '\n';
            const auto average = queries_.average(criteria);
            if (average) { out_ << "Average: " << std::fixed << std::setprecision(2) << *average / 100 << std::defaultfloat << '\n'; }
            else { out_ << "Average: no tickets\n"; }
            break;
        }
        case 19: {
            const auto criteria = read_criteria();
            const auto number = input_.integer("N");
            print_tickets(queries_.top(criteria, static_cast<std::size_t>(number)));
            break;
        }
        case 20: { const auto criteria = read_criteria(); out_ << "Deleted: " << commands_.erase_matching(criteria) << '\n'; break; }
        case 21:
            for (const auto& [key, entry] : tickets_.entries()) { out_ << key << ": " << entry.label << '\n'; }
            for (const auto& [key, entry] : criteria_.entries()) { out_ << key << ": " << entry.label << '\n'; }
            break;
        default: out_ << "Unknown menu item\n"; break;
        }
    }
    void Console::run() {
        while (true) {
            out_ << "\nAviation tickets - variant 15\n"
                    "1. List directions    2. Create direction  3. Find direction\n"
                    "4. Update direction   5. Delete direction\n"
                    "6. List flights       7. Create flight     8. Find flight\n"
                    "9. Update flight     10. Delete flight\n"
                    "11. List tickets     12. Create ticket    13. Find ticket\n"
                    "14. Update ticket    15. Delete ticket\n"
                    "16. Select by criteria  17. Count by criteria\n"
                    "18. Total and average   19. Top-N by price\n"
                    "20. Delete by criteria  21. Registered extensions\n"
                    "0. Exit\n";
            try {
                const auto action = input_.integer("Menu item");
                if (action == 0) { return; }
                execute(action);
            } catch (const EndOfInput&) { return; }
            catch (const std::exception& error) { out_ << "Error: " << error.what() << '\n'; }
        }
    }
}
