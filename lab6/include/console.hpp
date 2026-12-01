#ifndef LAB6_CONSOLE_HPP
#define LAB6_CONSOLE_HPP
#include "services.hpp"
#include <iosfwd>
#include <stdexcept>

namespace Aviation {
    class EndOfInput final : public std::runtime_error {
    public:
        EndOfInput() : std::runtime_error("End of input") {}
    };
    class Input {
    public:
        Input(std::istream& in, std::ostream& out);
        std::string text(std::string_view prompt);
        int integer(std::string_view prompt, int minimum = 0);
        Money money(std::string_view prompt);
    private:
        std::istream& in_;
        std::ostream& out_;
    };
    class CriterionTypes {
    public:
        using Factory = std::function<std::unique_ptr<TicketCriterion>(Input&)>;
        struct Entry { std::string label; Factory factory; };
        void add(std::string key, std::string label, Factory factory);
        [[nodiscard]] const std::map<std::string, Entry>& entries() const noexcept;
        [[nodiscard]] std::unique_ptr<TicketCriterion> create(const std::string& key, Input& input) const;
    private:
        std::map<std::string, Entry> entries_;
    };

    class Console {
    public:
        Console(Commands& commands, const Queries& queries, const TicketTypes& tickets,
                const CriterionTypes& criteria, std::istream& in, std::ostream& out);
        void run();
    private:
        Commands& commands_;
        const Queries& queries_;
        const TicketTypes& tickets_;
        const CriterionTypes& criteria_;
        Input input_;
        std::ostream& out_;
        void execute(int action);
        void print_direction(const Direction& value);
        void print_flight(const Flight& value);
        void print_ticket(const TicketView& value);
        void print_tickets(const std::vector<TicketView>& values);
        Direction read_direction();
        Flight read_flight();
        void write_ticket(bool updating);
        AllOf read_criteria();
    };
}
#endif
