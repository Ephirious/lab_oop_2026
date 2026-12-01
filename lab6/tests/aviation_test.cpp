#include "console.hpp"
#include <gtest/gtest.h>
#include <limits>
#include <sstream>
#include <utility>

namespace {
    using namespace Aviation;

    class AviationTest : public ::testing::Test {
    protected:
        MemoryRepository repository;
        TicketTypes types;
        QueryService queries{repository};
        CommandService commands{repository, queries, types};
        void SetUp() override {
            types.add("economy", "Economy", [](TicketData data) { return std::make_unique<EconomyTicket>(std::move(data)); });
            types.add("business", "Business", [](TicketData data) { return std::make_unique<BusinessTicket>(std::move(data)); });
            commands.create_direction({1, "Moscow", "Kazan"});
            commands.create_direction({2, "Moscow", "Sochi"});
            commands.create_flight({1, 1, "SU100", 500'000, 3});
            commands.create_flight({2, 2, "SU200", 700'000, 3});
            commands.create_ticket({1, 1, "Ivan"}, "economy");
            commands.create_ticket({2, 1, "Anna"}, "business");
            commands.create_ticket({3, 2, "Pavel"}, "economy");
        }
    };

    TEST(MoneyTest, ExactConversionAndFormatting) {
        EXPECT_EQ(parse_money("123.45"), 12345);
        EXPECT_EQ(parse_money("1.2"), 120);
        EXPECT_EQ(parse_money("0"), 0);
        EXPECT_EQ(format_money(1), "0.01");
        EXPECT_EQ(format_money(12345), "123.45");
    }
    TEST(MoneyTest, InvalidAndOverflowingInputAreRejected) {
        for (const auto* text : {"", "-1", "+1", "1.234", "1.", ".5", "1,2", "abc", "1.2.3", " 1"}) {
            EXPECT_THROW(static_cast<void>(parse_money(text)), std::invalid_argument) << text;
        }
        EXPECT_THROW(static_cast<void>(parse_money("99999999999999999999999")), std::out_of_range);
        const auto maximum = std::numeric_limits<Money>::max();
        EXPECT_EQ(parse_money(format_money(maximum)), maximum);
    }
    TEST_F(AviationTest, EconomyAndBusinessHaveDifferentBehavior) {
        const auto economy = queries.ticket(1);
        const auto business = queries.ticket(2);
        ASSERT_TRUE(economy);
        ASSERT_TRUE(business);
        EXPECT_EQ(economy->price, 500'000);
        EXPECT_EQ(business->price, 1'000'000);
        EXPECT_EQ(economy->baggage_kg, 10);
        EXPECT_EQ(business->baggage_kg, 30);
        EXPECT_FALSE(economy->refundable);
        EXPECT_TRUE(business->refundable);
    }
    TEST_F(AviationTest, CreateFindUpdateAndDeleteDirection) {
        commands.create_direction({3, "Kazan", "Omsk"});
        ASSERT_TRUE(queries.direction(3));
        commands.update_direction({3, "Kazan", "Perm"});
        EXPECT_EQ(queries.direction(3)->destination, "Perm");
        EXPECT_TRUE(commands.erase_direction(3));
        EXPECT_FALSE(queries.direction(3));
        EXPECT_FALSE(commands.erase_direction(3));
    }
    TEST_F(AviationTest, CreateFindUpdateAndDeleteFlight) {
        commands.create_flight({3, 2, "SU300", 100, 4});
        EXPECT_EQ(queries.flight(3)->direction_id, 2);
        commands.update_flight({3, 1, "SU301", 200, 5});
        EXPECT_EQ(queries.flight(3)->code, "SU301");
        EXPECT_TRUE(commands.erase_flight(3));
        EXPECT_FALSE(queries.flight(3));
    }
    TEST_F(AviationTest, CreateFindUpdateAndDeleteTicket) {
        commands.create_ticket({4, 2, "New"}, "economy");
        EXPECT_EQ(queries.ticket(4)->passenger, "New");
        commands.update_ticket({4, 1, "Updated"}, "business");
        EXPECT_EQ(queries.ticket(4)->price, 1'000'000);
        EXPECT_EQ(queries.ticket(4)->passenger, "Updated");
        EXPECT_TRUE(commands.erase_ticket(4));
        EXPECT_FALSE(queries.ticket(4));
        EXPECT_FALSE(commands.erase_ticket(4));
    }
    TEST_F(AviationTest, DuplicateIdsAreRejectedForAllTables) {
        EXPECT_THROW(commands.create_direction({1, "A", "B"}), std::invalid_argument);
        EXPECT_THROW(commands.create_flight({1, 1, "X", 100, 5}), std::invalid_argument);
        EXPECT_THROW(commands.create_ticket({1, 1, "X"}, "economy"), std::invalid_argument);
        EXPECT_EQ(queries.direction(1)->origin, "Moscow");
        EXPECT_EQ(queries.ticket(1)->passenger, "Ivan");
    }
    TEST_F(AviationTest, MissingForeignKeysAreRejected) {
        EXPECT_THROW(commands.create_flight({3, 99, "X", 100, 5}), std::invalid_argument);
        EXPECT_THROW(commands.create_ticket({4, 99, "X"}, "economy"), std::invalid_argument);
        EXPECT_FALSE(queries.flight(3));
        EXPECT_FALSE(queries.ticket(4));
    }
    TEST_F(AviationTest, ReferencedParentsCannotBeDeleted) {
        EXPECT_THROW(commands.erase_direction(1), std::invalid_argument);
        EXPECT_THROW(commands.erase_flight(1), std::invalid_argument);
        EXPECT_TRUE(commands.erase_ticket(1));
        EXPECT_TRUE(commands.erase_ticket(2));
        EXPECT_TRUE(commands.erase_flight(1));
        EXPECT_TRUE(commands.erase_direction(1));
    }
    TEST_F(AviationTest, InvalidRecordsAreRejected) {
        EXPECT_THROW(commands.create_direction({0, "A", "B"}), std::invalid_argument);
        EXPECT_THROW(commands.create_direction({3, "A", "A"}), std::invalid_argument);
        EXPECT_THROW(commands.create_flight({3, 1, "", 100, 5}), std::invalid_argument);
        EXPECT_THROW(commands.create_flight({3, 1, "X", -1, 5}), std::invalid_argument);
        EXPECT_THROW(commands.create_flight({3, 1, "X", 100, 0}), std::invalid_argument);
        EXPECT_THROW(commands.create_ticket({4, 1, ""}, "economy"), std::invalid_argument);
    }
    TEST_F(AviationTest, DirectionCriterionUsesJoinedDirection) {
        const auto values = queries.select(ByDirection(1));
        ASSERT_EQ(values.size(), 2U);
        EXPECT_EQ(values[0].id, 1);
        EXPECT_EQ(values[1].id, 2);
        EXPECT_EQ(values[0].destination, "Kazan");
    }
    TEST_F(AviationTest, PriceCriterionUsesFinalPriceAndIncludesEndpoints) {
        const auto values = queries.select(ByPrice(700'000, 1'000'000));
        ASSERT_EQ(values.size(), 2U);
        EXPECT_EQ(values[0].id, 2);
        EXPECT_EQ(values[1].id, 3);
        EXPECT_EQ(queries.count(ByPrice(500'000, 500'000)), 1U);
        EXPECT_THROW(ByPrice(100, 99), std::invalid_argument);
    }
    TEST_F(AviationTest, MultipleCriteriaComposeWithAnd) {
        AllOf criterion;
        criterion.add(std::make_unique<ByDirection>(1));
        criterion.add(std::make_unique<ByPrice>(600'000, 1'000'000));
        const auto values = queries.select(criterion);
        ASSERT_EQ(values.size(), 1U);
        EXPECT_EQ(values[0].id, 2);
        EXPECT_EQ(queries.count(AllOf()), 3U);
    }
    TEST_F(AviationTest, CountTotalAndAverageUseCriterion) {
        EXPECT_EQ(queries.count(ByDirection(1)), 2U);
        EXPECT_EQ(queries.total(ByDirection(1)), 1'500'000);
        ASSERT_TRUE(queries.average(ByDirection(1)));
        EXPECT_EQ(*queries.average(ByDirection(1)), 750'000.0L);
        EXPECT_EQ(queries.total(AllTickets()), 2'200'000);
    }
    TEST_F(AviationTest, EmptyQueryHasZeroTotalAndNoAverage) {
        const ByDirection missing(99);
        EXPECT_EQ(queries.count(missing), 0U);
        EXPECT_EQ(queries.total(missing), 0);
        EXPECT_FALSE(queries.average(missing));
        EXPECT_TRUE(queries.top(missing, 10).empty());
    }
    TEST_F(AviationTest, TopNUsesDescendingPriceAndHandlesZeroAndLargeN) {
        const auto values = queries.top(AllTickets(), 2);
        ASSERT_EQ(values.size(), 2U);
        EXPECT_EQ(values[0].id, 2);
        EXPECT_EQ(values[1].id, 3);
        EXPECT_TRUE(queries.top(AllTickets(), 0).empty());
        EXPECT_EQ(queries.top(AllTickets(), 99).size(), 3U);
    }
    TEST_F(AviationTest, TopNBreaksEqualPricesById) {
        commands.create_ticket({4, 2, "Other"}, "economy");
        const auto values = queries.top(ByDirection(2), 2);
        ASSERT_EQ(values.size(), 2U);
        EXPECT_EQ(values[0].id, 3);
        EXPECT_EQ(values[1].id, 4);
    }
    TEST_F(AviationTest, DeleteByCriterionUsesSnapshotAndKeepsParents) {
        EXPECT_EQ(commands.erase_matching(ByDirection(1)), 2U);
        EXPECT_EQ(queries.count(AllTickets()), 1U);
        EXPECT_TRUE(queries.ticket(3));
        EXPECT_TRUE(queries.flight(1));
        EXPECT_EQ(commands.erase_matching(ByDirection(1)), 0U);
    }
    TEST_F(AviationTest, FlightCapacityAndCapacityReductionAreChecked) {
        commands.create_ticket({4, 1, "Last seat"}, "economy");
        EXPECT_THROW(commands.create_ticket({5, 1, "Overflow"}, "economy"), std::invalid_argument);
        EXPECT_THROW(commands.update_flight({1, 1, "SU100", 500'000, 2}), std::invalid_argument);
        EXPECT_EQ(queries.flight(1)->capacity, 3);
        commands.update_ticket({4, 1, "Same seat"}, "business");
        EXPECT_EQ(queries.ticket(4)->ticket_class, "business");
    }
    TEST_F(AviationTest, FailedTicketUpdatePreservesOldRecord) {
        EXPECT_THROW(commands.update_ticket({1, 99, "Changed"}, "business"), std::invalid_argument);
        EXPECT_THROW(commands.update_ticket({1, 1, "Changed"}, "unknown"), std::invalid_argument);
        EXPECT_EQ(queries.ticket(1)->passenger, "Ivan");
        EXPECT_EQ(queries.ticket(1)->ticket_class, "economy");
    }
    TEST_F(AviationTest, MissingUpdatesAreRejected) {
        EXPECT_THROW(commands.update_direction({99, "A", "B"}), std::invalid_argument);
        EXPECT_THROW(commands.update_flight({99, 1, "X", 100, 2}), std::invalid_argument);
        EXPECT_THROW(commands.update_ticket({99, 1, "X"}, "economy"), std::invalid_argument);
        EXPECT_FALSE(queries.direction(99));
    }
    TEST_F(AviationTest, QueriesReturnIndependentImmutableSnapshots) {
        auto view = queries.ticket(1);
        ASSERT_TRUE(view);
        view->passenger = "Local copy";
        EXPECT_EQ(queries.ticket(1)->passenger, "Ivan");
        commands.update_direction({1, "Moscow", "Perm"});
        EXPECT_EQ(queries.ticket(1)->destination, "Perm");
        EXPECT_EQ(view->destination, "Kazan");
        commands.update_flight({1, 1, "SU100", 600'000, 3});
        EXPECT_EQ(queries.ticket(2)->price, 1'200'000);
        EXPECT_EQ(view->price, 500'000);
    }
    TEST_F(AviationTest, NewTicketSubclassWorksThroughRegistryServicesAndUnchangedMenu) {
        class PremiumTicket final : public Ticket {
        public:
            using Ticket::Ticket;
            std::string_view class_name() const noexcept override { return "premium"; }
            Money price(Money base) const override { return base * 3; }
            int baggage_kg() const noexcept override { return 50; }
            bool refundable() const noexcept override { return true; }
        };
        types.add("premium", "New premium class", [](TicketData data) { return std::make_unique<PremiumTicket>(std::move(data)); });
        CriterionTypes criteria;
        std::istringstream in("12\n4\n2\nNew Passenger\npremium\n11\n0\n");
        std::ostringstream out;
        Console menu(commands, queries, types, criteria, in, out);
        menu.run();
        ASSERT_TRUE(queries.ticket(4));
        EXPECT_EQ(queries.ticket(4)->price, 2'100'000);
        EXPECT_NE(out.str().find("New premium class"), std::string::npos);
        EXPECT_NE(out.str().find("baggage=50kg"), std::string::npos);
    }
    TEST_F(AviationTest, NewCriterionWorksThroughRegistryAndUnchangedMenu) {
        class Refundable final : public TicketCriterion {
        public:
            bool matches(const TicketView& value) const override { return value.refundable; }
        };
        CriterionTypes criteria;
        criteria.add("refund", "Only refundable", [](Input&) { return std::make_unique<Refundable>(); });
        std::istringstream in("16\n1\nrefund\n0\n");
        std::ostringstream out;
        Console menu(commands, queries, types, criteria, in, out);
        menu.run();
        EXPECT_NE(out.str().find("Only refundable"), std::string::npos);
        EXPECT_NE(out.str().find("Tickets: 1"), std::string::npos);
        EXPECT_NE(out.str().find("Anna"), std::string::npos);
        EXPECT_EQ(out.str().find("Ivan"), std::string::npos);
    }
    TEST_F(AviationTest, InvalidRegistryEntriesAndFactoriesAreRejected) {
        EXPECT_THROW(types.add("economy", "Duplicate", [](TicketData data) { return std::make_unique<EconomyTicket>(std::move(data)); }), std::invalid_argument);
        EXPECT_THROW(types.add("empty", "Empty", {}), std::invalid_argument);
        types.add("null", "Null", [](TicketData) -> std::unique_ptr<Ticket> { return {}; });
        EXPECT_THROW(commands.create_ticket({4, 2, "X"}, "null"), std::invalid_argument);
        EXPECT_FALSE(queries.ticket(4));
        CriterionTypes criteria;
        criteria.add("null", "Null", [](Input&) -> std::unique_ptr<TicketCriterion> { return {}; });
        std::istringstream in;
        std::ostringstream out;
        Input input(in, out);
        EXPECT_THROW(static_cast<void>(criteria.create("null", input)), std::invalid_argument);
        EXPECT_THROW(static_cast<void>(criteria.create("missing", input)), std::invalid_argument);
    }
    TEST_F(AviationTest, ConsoleRecoversFromBadInputAndHandlesEndOfInput) {
        CriterionTypes criteria;
        std::istringstream in("abc\n99\n3\n999\n0\n");
        std::ostringstream out;
        Console menu(commands, queries, types, criteria, in, out);
        menu.run();
        EXPECT_NE(out.str().find("Enter an integer"), std::string::npos);
        EXPECT_NE(out.str().find("Unknown menu item"), std::string::npos);
        EXPECT_NE(out.str().find("Not found"), std::string::npos);
        std::istringstream truncated("12\n4\n");
        Console truncated_menu(commands, queries, types, criteria, truncated, out);
        EXPECT_NO_THROW(truncated_menu.run());
        EXPECT_FALSE(queries.ticket(4));
    }
    TEST_F(AviationTest, ConsoleExposesCrudForAllThreeTables) {
        CriterionTypes criteria;
        std::istringstream in(
            "2\n3\nKazan\nOmsk\n3\n3\n4\n3\nKazan\nPerm\n"
            "7\n3\n3\nSU300\n100.00\n2\n8\n3\n9\n3\n3\nSU301\n200.00\n2\n"
            "12\n4\n3\nNew User\neconomy\n13\n4\n14\n4\n3\nUpdated User\nbusiness\n"
            "15\n4\n10\n3\n5\n3\n0\n");
        std::ostringstream out;
        Console menu(commands, queries, types, criteria, in, out);
        menu.run();
        EXPECT_EQ(out.str().find("Error:"), std::string::npos) << out.str();
        EXPECT_NE(out.str().find("New User"), std::string::npos);
        EXPECT_FALSE(queries.ticket(4));
        EXPECT_FALSE(queries.flight(3));
        EXPECT_FALSE(queries.direction(3));
    }
}
