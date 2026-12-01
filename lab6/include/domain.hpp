#ifndef LAB6_DOMAIN_HPP
#define LAB6_DOMAIN_HPP

#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace Aviation {
    using Id = int;
    using Money = std::int64_t; // kopecks, never a floating-point amount
    constexpr Money maximum_base_price = 1'000'000'000'000;
    [[nodiscard]] Money parse_money(std::string_view text);
    [[nodiscard]] std::string format_money(Money money);

    struct Direction { Id id; std::string origin; std::string destination; };
    struct Flight { Id id; Id direction_id; std::string code; Money base_price; int capacity; };
    struct TicketData { Id id; Id flight_id; std::string passenger; };

    class Ticket {
    public:
        explicit Ticket(TicketData data);
        virtual ~Ticket() = default;
        [[nodiscard]] const TicketData& data() const noexcept;
        [[nodiscard]] virtual std::string_view class_name() const noexcept = 0;
        [[nodiscard]] virtual Money price(Money base_price) const = 0;
        [[nodiscard]] virtual int baggage_kg() const noexcept = 0;
        [[nodiscard]] virtual bool refundable() const noexcept = 0;
    private:
        TicketData data_;
    };

    class EconomyTicket final : public Ticket {
    public:
        using Ticket::Ticket;
        std::string_view class_name() const noexcept override;
        Money price(Money base_price) const override;
        int baggage_kg() const noexcept override;
        bool refundable() const noexcept override;
    };
    class BusinessTicket final : public Ticket {
    public:
        using Ticket::Ticket;
        std::string_view class_name() const noexcept override;
        Money price(Money base_price) const override;
        int baggage_kg() const noexcept override;
        bool refundable() const noexcept override;
    };

    struct TicketView {
        Id id;
        Id flight_id;
        Id direction_id;
        std::string origin;
        std::string destination;
        std::string flight_code;
        std::string passenger;
        std::string ticket_class;
        Money price;
        int baggage_kg;
        bool refundable;
    };

    class TicketCriterion {
    public:
        virtual ~TicketCriterion() = default;
        [[nodiscard]] virtual bool matches(const TicketView& ticket) const = 0;
    };
    class AllTickets final : public TicketCriterion {
    public:
        bool matches(const TicketView& ticket) const override;
    };
    class ByDirection final : public TicketCriterion {
    public:
        explicit ByDirection(Id direction_id);
        bool matches(const TicketView& ticket) const override;
    private:
        Id direction_id_;
    };
    class ByPrice final : public TicketCriterion {
    public:
        ByPrice(Money minimum, Money maximum);
        bool matches(const TicketView& ticket) const override;
    private:
        Money minimum_;
        Money maximum_;
    };
    class AllOf final : public TicketCriterion {
    public:
        void add(std::unique_ptr<TicketCriterion> criterion);
        bool matches(const TicketView& ticket) const override;
    private:
        std::vector<std::unique_ptr<TicketCriterion>> criteria_;
    };

    class TicketTypes {
    public:
        using Factory = std::function<std::unique_ptr<Ticket>(TicketData)>;
        struct Entry { std::string label; Factory factory; };
        void add(std::string key, std::string label, Factory factory);
        [[nodiscard]] const std::map<std::string, Entry>& entries() const noexcept;
        [[nodiscard]] std::unique_ptr<Ticket> create(const std::string& key, TicketData data) const;
    private:
        std::map<std::string, Entry> entries_;
    };
}
#endif
