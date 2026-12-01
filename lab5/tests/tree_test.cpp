#include "apartment.hpp"
#include "criterion.hpp"
#include "tree.hpp"

#include <gtest/gtest.h>
#include <limits>
#include <sstream>
#include <type_traits>
#include <utility>
#include <vector>

namespace {
    using namespace Housing;

    Tree make_tree() {
        Tree tree;
        tree.insert(Apartment("A", 60, 9'000'000));
        tree.insert(Apartment("B", 40, 4'000'000));
        tree.insert(Apartment("C", 80, 16'000'000));
        tree.insert(Apartment("D", 30, 2'400'000));
        tree.insert(Apartment("E", 50, 6'000'000));
        tree.insert(Apartment("F", 70, 8'400'000));
        return tree;
    }

    std::vector<double> keys(const Selection& selection) {
        std::vector<double> result;
        for (std::size_t i = 0; i < selection.size(); ++i) {
            const auto apartment = selection[i].lock();
            EXPECT_TRUE(apartment);
            if (apartment) { result.push_back(apartment->area()); }
        }
        return result;
    }

    class TreeTest : public ::testing::Test {
        void SetUp() override { ASSERT_EQ(Apartment::live_count(), 0U); }
        void TearDown() override { EXPECT_EQ(Apartment::live_count(), 0U); }
    };

    TEST_F(TreeTest, EmptyTreeHasZeroSizeAndHeight) {
        const Tree tree;
        EXPECT_EQ(tree.size(), 0U);
        EXPECT_EQ(tree.height(), 0U);
        EXPECT_TRUE(tree.traverse().empty());
    }
    TEST_F(TreeTest, InsertionAndDuplicateUseOnlyArea) {
        Tree tree;
        EXPECT_TRUE(tree.insert(Apartment("First", 40, 100)));
        EXPECT_FALSE(tree.insert(Apartment("Different", 40, 900)));
        EXPECT_EQ(tree.size(), 1U);
        EXPECT_EQ(Apartment::live_count(), 1U);
    }
    TEST_F(TreeTest, ComparisonIgnoresAddressAndPrice) {
        const Apartment a("A", 40, 100), b("B", 40, 900), c("A", 50, 50);
        EXPECT_EQ(a, b);
        EXPECT_FALSE(a < b);
        EXPECT_FALSE(b < a);
        EXPECT_TRUE(a < c);
    }
    TEST_F(TreeTest, FindReturnsStoredRecordUsingKeyOnlyReference) {
        const auto tree = make_tree();
        const auto found = tree.find(Apartment(40)).lock();
        ASSERT_TRUE(found);
        EXPECT_EQ(found->address(), "B");
        EXPECT_DOUBLE_EQ(found->price(), 4'000'000);
    }
    TEST_F(TreeTest, MissingAndErasedKeysHaveEmptyObservers) {
        auto tree = make_tree();
        EXPECT_TRUE(tree.find(Apartment(99)).expired());
        EXPECT_TRUE(tree.erase(Apartment(40)));
        EXPECT_TRUE(tree.find(Apartment(40)).expired());
    }
    TEST_F(TreeTest, HeightCountsNodesOnLongestPath) {
        Tree tree;
        tree.insert(Apartment("A", 10, 0));
        EXPECT_EQ(tree.height(), 1U);
        tree.insert(Apartment("B", 20, 0));
        tree.insert(Apartment("C", 30, 0));
        EXPECT_EQ(tree.height(), 3U);
        EXPECT_EQ(make_tree().height(), 3U);
    }
    TEST_F(TreeTest, TraversalsHaveOppositeSortedOrders) {
        const auto tree = make_tree();
        EXPECT_EQ(keys(tree.traverse()), (std::vector<double>{30, 40, 50, 60, 70, 80}));
        EXPECT_EQ(keys(tree.traverse(true)), (std::vector<double>{80, 70, 60, 50, 40, 30}));
    }
    TEST_F(TreeTest, EraseLeafPreservesOrdering) {
        auto tree = make_tree();
        EXPECT_TRUE(tree.erase(Apartment(30)));
        EXPECT_EQ(tree.size(), 5U);
        EXPECT_EQ(keys(tree.traverse()), (std::vector<double>{40, 50, 60, 70, 80}));
    }
    TEST_F(TreeTest, EraseNodeWithOneChildPreservesOrdering) {
        auto tree = make_tree();
        EXPECT_TRUE(tree.erase(Apartment(80)));
        EXPECT_EQ(tree.size(), 5U);
        EXPECT_EQ(keys(tree.traverse()), (std::vector<double>{30, 40, 50, 60, 70}));
    }
    TEST_F(TreeTest, EraseTwoChildRootExpiresOnlyItsRecord) {
        auto tree = make_tree();
        const auto removed = tree.find(Apartment(60));
        const auto successor = tree.find(Apartment(70));
        EXPECT_TRUE(tree.erase(Apartment(60)));
        EXPECT_TRUE(removed.expired());
        ASSERT_FALSE(successor.expired());
        EXPECT_EQ(successor.lock(), tree.find(Apartment(70)).lock());
        EXPECT_EQ(keys(tree.traverse()), (std::vector<double>{30, 40, 50, 70, 80}));
        EXPECT_EQ(tree.size(), 5U);
    }
    TEST_F(TreeTest, SuccessorWithRightChildIsReattached) {
        Tree tree;
        for (const double area : {50, 30, 90, 60, 70}) { tree.insert(Apartment("A", area, 1)); }
        EXPECT_TRUE(tree.erase(Apartment(50)));
        EXPECT_EQ(keys(tree.traverse()), (std::vector<double>{30, 60, 70, 90}));
    }
    TEST_F(TreeTest, EraseOnlyRootMakesTreeEmpty) {
        Tree tree;
        tree.insert(Apartment("A", 10, 0));
        EXPECT_TRUE(tree.erase(Apartment(10)));
        EXPECT_EQ(tree.size(), 0U);
        EXPECT_EQ(tree.height(), 0U);
        EXPECT_EQ(Apartment::live_count(), 0U);
    }
    TEST_F(TreeTest, EraseMissingKeyDoesNotChangeTree) {
        auto tree = make_tree();
        EXPECT_FALSE(tree.erase(Apartment(99)));
        EXPECT_EQ(tree.size(), 6U);
        EXPECT_EQ(tree.height(), 3U);
    }
    TEST_F(TreeTest, VariantCriterionSelectsInKeyOrderAndExcludesBoundary) {
        const auto tree = make_tree();
        const PricePerSquareMetreBelow criterion(120'000);
        EXPECT_EQ(keys(tree.select(criterion)), (std::vector<double>{30, 40}));
    }
    TEST_F(TreeTest, EmptySelectionAndSecondCriterionAreSupported) {
        const auto tree = make_tree();
        EXPECT_TRUE(tree.select(PricePerSquareMetreBelow(0)).empty());
        EXPECT_EQ(tree.select(AllApartments()).size(), 6U);
        EXPECT_TRUE(Tree().select(AllApartments()).empty());
    }
    TEST_F(TreeTest, SelectionDoesNotChangeSizeHeightOrTraversal) {
        const auto tree = make_tree();
        const auto before = keys(tree.traverse());
        const auto selection = tree.select(PricePerSquareMetreBelow(130'000));
        EXPECT_EQ(selection.size(), 4U);
        EXPECT_EQ(tree.size(), 6U);
        EXPECT_EQ(tree.height(), 3U);
        EXPECT_EQ(keys(tree.traverse()), before);
    }
    TEST_F(TreeTest, NewCriterionRequiresNoTreeChangesAndIsCalledOncePerRecord) {
        class CountingCriterion final : public Criterion {
        public:
            mutable std::size_t calls = 0;
            bool matches(const Apartment& value) const override { ++calls; return value.area() >= 60; }
        } criterion;
        const auto tree = make_tree();
        EXPECT_EQ(keys(tree.select(criterion)), (std::vector<double>{60, 70, 80}));
        EXPECT_EQ(criterion.calls, tree.size());
    }
    TEST_F(TreeTest, SelectionCopyHasSeparateArrayButSameObservers) {
        auto tree = make_tree();
        auto original = tree.select(AllApartments());
        Selection copy(original);
        EXPECT_NE(&copy[0], &original[0]);
        copy.push_back({});
        EXPECT_EQ(original.size(), 6U);
        EXPECT_EQ(copy.size(), 7U);
        tree.erase(Apartment(30));
        EXPECT_TRUE(copy[0].expired());
        EXPECT_TRUE(original[0].expired());
        EXPECT_EQ(copy.size(), 7U);
    }
    TEST_F(TreeTest, SelectionCopyAssignmentAndSelfAssignmentAreSafe) {
        const auto tree = make_tree();
        Selection copy;
        copy = tree.select(AllApartments());
        Selection assigned;
        assigned = copy;
        assigned = assigned;
        EXPECT_NE(&copy[0], &assigned[0]);
        EXPECT_EQ(keys(copy), keys(assigned));
    }
    TEST_F(TreeTest, SelectionMoveConstructorAndAssignmentEmptySources) {
        const auto tree = make_tree();
        auto source = tree.select(AllApartments());
        Selection moved(std::move(source));
        EXPECT_TRUE(source.empty());
        EXPECT_EQ(source.capacity(), 0U);
        Selection assigned;
        assigned = std::move(moved);
        EXPECT_TRUE(moved.empty());
        EXPECT_EQ(moved.capacity(), 0U);
        EXPECT_EQ(assigned.size(), 6U);
    }
    TEST_F(TreeTest, SelectionCapacityDoublesAndAtChecksBounds) {
        Selection selection;
        EXPECT_EQ(selection.capacity(), 0U);
        EXPECT_THROW(static_cast<void>(selection.at(0)), std::out_of_range);
        for (int i = 0; i < 9; ++i) { selection.push_back({}); }
        EXPECT_EQ(selection.size(), 9U);
        EXPECT_EQ(selection.capacity(), 16U);
        EXPECT_TRUE(selection.at(8).expired());
        EXPECT_THROW(static_cast<void>(selection.at(9)), std::out_of_range);
    }
    TEST_F(TreeTest, ErasureExpiresObserverWithoutShrinkingSelection) {
        auto tree = make_tree();
        const auto selection = tree.select(AllApartments());
        tree.erase(Apartment(30));
        EXPECT_EQ(selection.size(), 6U);
        EXPECT_TRUE(selection[0].expired());
        EXPECT_EQ(Apartment::live_count(), 5U);
    }
    TEST_F(TreeTest, SelectionDoesNotKeepTreeRecordsAlive) {
        Selection selection;
        {
            const auto tree = make_tree();
            selection = tree.select(AllApartments());
            EXPECT_EQ(Apartment::live_count(), 6U);
        }
        EXPECT_EQ(Apartment::live_count(), 0U);
        for (std::size_t i = 0; i < selection.size(); ++i) { EXPECT_TRUE(selection[i].expired()); }
        std::ostringstream out;
        out << selection;
        EXPECT_NE(out.str().find("[expired]"), std::string::npos);
    }
    TEST_F(TreeTest, TreeMoveConstructorAndAssignmentEmptySourcesAndReleaseOldRecords) {
        static_assert(!std::is_copy_constructible_v<Tree>);
        static_assert(!std::is_copy_assignable_v<Tree>);
        auto source = make_tree();
        Tree moved(std::move(source));
        EXPECT_EQ(source.size(), 0U);
        EXPECT_EQ(source.height(), 0U);
        Tree target;
        target.insert(Apartment("Old", 5, 5));
        const auto old = target.find(Apartment(5));
        target = std::move(moved);
        EXPECT_TRUE(old.expired());
        EXPECT_EQ(moved.size(), 0U);
        EXPECT_EQ(moved.height(), 0U);
        EXPECT_EQ(target.size(), 6U);
        EXPECT_EQ(Apartment::live_count(), 6U);
    }
    TEST_F(TreeTest, EveryPayloadConstructorCountsAndAssignmentsDoNot) {
        Apartment first("A", 10, 100);
        Apartment second(first);
        Apartment third(std::move(second));
        EXPECT_EQ(Apartment::live_count(), 3U);
        first = third;
        second = std::move(third);
        EXPECT_EQ(Apartment::live_count(), 3U);
    }
    TEST_F(TreeTest, InvalidDataAndThresholdAreRejectedWithoutLeaking) {
        Tree tree;
        EXPECT_THROW(tree.insert(Apartment(10)), std::invalid_argument);
        EXPECT_THROW(Apartment("", 10, 10), std::invalid_argument);
        EXPECT_THROW(Apartment(0), std::invalid_argument);
        EXPECT_THROW(Apartment("A", -1, 10), std::invalid_argument);
        EXPECT_THROW(Apartment("A", 10, -1), std::invalid_argument);
        EXPECT_THROW(Apartment(std::numeric_limits<double>::quiet_NaN()), std::invalid_argument);
        EXPECT_THROW(Apartment("A", 10, std::numeric_limits<double>::infinity()), std::invalid_argument);
        EXPECT_THROW(PricePerSquareMetreBelow(-1), std::invalid_argument);
    }
}
