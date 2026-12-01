#include "repository.hpp"
#include <algorithm>
#include <iterator>
#include <stdexcept>
#include <utility>
namespace Aviation {
    const Direction* MemoryRepository::direction(Id id) const {
        const auto found = directions_.find(id);
        return found == directions_.end() ? nullptr : &found->second;
    }
    const Flight* MemoryRepository::flight(Id id) const {
        const auto found = flights_.find(id);
        return found == flights_.end() ? nullptr : &found->second;
    }
    const Ticket* MemoryRepository::ticket(Id id) const {
        const auto found = tickets_.find(id);
        return found == tickets_.end() ? nullptr : found->second.get();
    }
    std::vector<Direction> MemoryRepository::directions() const {
        std::vector<Direction> result;
        std::transform(directions_.begin(), directions_.end(), std::back_inserter(result),
                       [](const auto& pair) { return pair.second; });
        return result;
    }
    std::vector<Flight> MemoryRepository::flights() const {
        std::vector<Flight> result;
        std::transform(flights_.begin(), flights_.end(), std::back_inserter(result),
                       [](const auto& pair) { return pair.second; });
        return result;
    }
    std::vector<const Ticket*> MemoryRepository::tickets() const {
        std::vector<const Ticket*> result;
        std::transform(tickets_.begin(), tickets_.end(), std::back_inserter(result),
                       [](const auto& pair) { return pair.second.get(); });
        return result;
    }
    void MemoryRepository::put_direction(Direction value) { directions_.insert_or_assign(value.id, std::move(value)); }
    void MemoryRepository::put_flight(Flight value) { flights_.insert_or_assign(value.id, std::move(value)); }
    void MemoryRepository::put_ticket(std::unique_ptr<Ticket> value) {
        if (!value) { throw std::invalid_argument("Null ticket"); }
        const auto id = value->data().id;
        tickets_.insert_or_assign(id, std::move(value));
    }
    bool MemoryRepository::erase_direction(Id id) { return directions_.erase(id) != 0; }
    bool MemoryRepository::erase_flight(Id id) { return flights_.erase(id) != 0; }
    bool MemoryRepository::erase_ticket(Id id) { return tickets_.erase(id) != 0; }
}
