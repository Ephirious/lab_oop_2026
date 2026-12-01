#ifndef LAB6_SERVICES_HPP
#define LAB6_SERVICES_HPP
#include "repository.hpp"
#include <optional>

namespace Aviation {
    class Queries {
    public:
        virtual ~Queries() = default;
        virtual std::vector<Direction> directions() const = 0;
        virtual std::vector<Flight> flights() const = 0;
        virtual std::optional<Direction> direction(Id id) const = 0;
        virtual std::optional<Flight> flight(Id id) const = 0;
        virtual std::optional<TicketView> ticket(Id id) const = 0;
        virtual std::vector<TicketView> select(const TicketCriterion& criterion) const = 0;
        virtual std::size_t count(const TicketCriterion& criterion) const = 0;
        virtual Money total(const TicketCriterion& criterion) const = 0;
        virtual std::optional<long double> average(const TicketCriterion& criterion) const = 0;
        virtual std::vector<TicketView> top(const TicketCriterion& criterion, std::size_t number) const = 0;
    };
    class Commands {
    public:
        virtual ~Commands() = default;
        virtual void create_direction(Direction value) = 0;
        virtual void update_direction(Direction value) = 0;
        virtual bool erase_direction(Id id) = 0;
        virtual void create_flight(Flight value) = 0;
        virtual void update_flight(Flight value) = 0;
        virtual bool erase_flight(Id id) = 0;
        virtual void create_ticket(TicketData data, const std::string& type) = 0;
        virtual void update_ticket(TicketData data, const std::string& type) = 0;
        virtual bool erase_ticket(Id id) = 0;
        virtual std::size_t erase_matching(const TicketCriterion& criterion) = 0;
    };

    class QueryService final : public Queries {
    public:
        explicit QueryService(const ReadRepository& repository);
        std::vector<Direction> directions() const override;
        std::vector<Flight> flights() const override;
        std::optional<Direction> direction(Id id) const override;
        std::optional<Flight> flight(Id id) const override;
        std::optional<TicketView> ticket(Id id) const override;
        std::vector<TicketView> select(const TicketCriterion& criterion) const override;
        std::size_t count(const TicketCriterion& criterion) const override;
        Money total(const TicketCriterion& criterion) const override;
        std::optional<long double> average(const TicketCriterion& criterion) const override;
        std::vector<TicketView> top(const TicketCriterion& criterion, std::size_t number) const override;
    private:
        const ReadRepository& repository_;
        TicketView view(const Ticket& ticket) const;
    };

    class CommandService final : public Commands {
    public:
        CommandService(WriteRepository& repository, const Queries& queries, const TicketTypes& types);
        void create_direction(Direction value) override;
        void update_direction(Direction value) override;
        bool erase_direction(Id id) override;
        void create_flight(Flight value) override;
        void update_flight(Flight value) override;
        bool erase_flight(Id id) override;
        void create_ticket(TicketData data, const std::string& type) override;
        void update_ticket(TicketData data, const std::string& type) override;
        bool erase_ticket(Id id) override;
        std::size_t erase_matching(const TicketCriterion& criterion) override;
    private:
        WriteRepository& repository_;
        const Queries& queries_;
        const TicketTypes& types_;
        static void validate_direction(const Direction& value);
        void validate_flight(const Flight& value) const;
        void save_ticket(TicketData data, const std::string& type, bool updating);
    };
}
#endif
