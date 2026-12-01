#include "console.hpp"
#include <iostream>
#include <utility>

int main() {
    using namespace Aviation;
    // Composition root: all concrete choices and registrations live here.
    TicketTypes tickets;
    tickets.add("economy", "Economy: base price, 10kg, nonrefundable", [](TicketData data) { return std::make_unique<EconomyTicket>(std::move(data)); });
    tickets.add("business", "Business: double price, 30kg, refundable", [](TicketData data) { return std::make_unique<BusinessTicket>(std::move(data)); });

    CriterionTypes criteria;
    criteria.add("direction", "By direction ID", [](Input& input) { return std::make_unique<ByDirection>(input.integer("Direction ID", 1)); });
    criteria.add("price", "By inclusive price interval", [](Input& input) {
        const auto minimum = input.money("Minimum price in rubles");
        const auto maximum = input.money("Maximum price in rubles");
        return std::make_unique<ByPrice>(minimum, maximum);
    });

    MemoryRepository repository;
    QueryService queries(repository);
    CommandService commands(repository, queries, tickets);
    commands.create_direction({1, "Moscow", "Kazan"});
    commands.create_direction({2, "Moscow", "Sochi"});
    commands.create_flight({1, 1, "SU100", parse_money("5000"), 100});
    commands.create_flight({2, 2, "SU200", parse_money("7000"), 80});
    commands.create_ticket({1, 1, "Ivan Petrov"}, "economy");
    commands.create_ticket({2, 1, "Anna Sokolova"}, "business");
    commands.create_ticket({3, 2, "Pavel Smirnov"}, "economy");
    Console menu(commands, queries, tickets, criteria, std::cin, std::cout);
    menu.run();
}
