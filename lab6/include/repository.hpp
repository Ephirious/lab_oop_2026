#ifndef LAB6_REPOSITORY_HPP
#define LAB6_REPOSITORY_HPP
#include "domain.hpp"

namespace Aviation {
    // Read side exposes immutable borrowed objects and value snapshots.
    class ReadRepository {
    public:
        virtual ~ReadRepository() = default;
        virtual const Direction* direction(Id id) const = 0;
        virtual const Flight* flight(Id id) const = 0;
        virtual const Ticket* ticket(Id id) const = 0;
        virtual std::vector<Direction> directions() const = 0;
        virtual std::vector<Flight> flights() const = 0;
        virtual std::vector<const Ticket*> tickets() const = 0;
    };
    class WriteRepository : public ReadRepository {
    public:
        virtual void put_direction(Direction value) = 0;
        virtual void put_flight(Flight value) = 0;
        virtual void put_ticket(std::unique_ptr<Ticket> value) = 0;
        virtual bool erase_direction(Id id) = 0;
        virtual bool erase_flight(Id id) = 0;
        virtual bool erase_ticket(Id id) = 0;
    };
    class MemoryRepository final : public WriteRepository {
    public:
        const Direction* direction(Id id) const override;
        const Flight* flight(Id id) const override;
        const Ticket* ticket(Id id) const override;
        std::vector<Direction> directions() const override;
        std::vector<Flight> flights() const override;
        std::vector<const Ticket*> tickets() const override;
        void put_direction(Direction value) override;
        void put_flight(Flight value) override;
        void put_ticket(std::unique_ptr<Ticket> value) override;
        bool erase_direction(Id id) override;
        bool erase_flight(Id id) override;
        bool erase_ticket(Id id) override;
    private:
        std::map<Id, Direction> directions_;
        std::map<Id, Flight> flights_;
        std::map<Id, std::unique_ptr<Ticket>> tickets_;
    };
}
#endif
