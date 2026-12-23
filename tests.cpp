#include "tree.h"

#include <gtest/gtest.h>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace {
ProductTree sample() {
    ProductTree tree;
    tree.insert(Product("Root", "A", 50));
    tree.insert(Product("Left", "B", 25));
    tree.insert(Product("Right", "A", 75));
    tree.insert(Product("Leaf", "C", 10));
    tree.insert(Product("Successor", "B", 60));
    tree.insert(Product("Successor-child", "A", 65));
    return tree;
}

void expectPrices(const Selection& selection, const double* prices, std::size_t count) {
    ASSERT_EQ(selection.size(), count);
    for (std::size_t i = 0; i < count; ++i) {
        const auto record = selection[i].lock();
        ASSERT_TRUE(record);
        EXPECT_DOUBLE_EQ(record->price(), prices[i]);
    }
}
}

TEST(Tree, RejectsDuplicatePrice) {
    ProductTree tree;
    EXPECT_TRUE(tree.insert(Product("Pencil", "Office", 16)));
    EXPECT_FALSE(tree.insert(Product("Album", "Art", 16)));
    EXPECT_EQ(tree.size(), 1u);
}

TEST(Tree, SearchReturnsRealPayload) {
    const auto tree = sample();
    const auto product = tree.find(Product(25)).lock();
    ASSERT_TRUE(product);
    EXPECT_STREQ(product->title(), "Left");
    EXPECT_STREQ(product->category(), "B");
}

TEST(Tree, MissingKeyHasNoObservation) {
    const auto tree = sample();
    EXPECT_TRUE(tree.find(Product(100)).expired());
}

TEST(Tree, HeightOnEmptyLeafAndDeeperTree) {
    ProductTree tree;
    EXPECT_EQ(tree.height(), 0u);
    tree.insert(Product(42));
    EXPECT_EQ(tree.height(), 1u);
    EXPECT_EQ(sample().height(), 4u);
}

TEST(Tree, InOrderAndReverseTraversal) {
    const auto tree = sample();
    const double ascending[]{10, 25, 50, 60, 65, 75};
    const double descending[]{75, 65, 60, 50, 25, 10};
    expectPrices(tree.select(AllProducts{}), ascending, 6);
    expectPrices(tree.select(AllProducts{}, Traversal::descending), descending, 6);
}

TEST(Tree, RemovesLeafAndMaintainsOrder) {
    auto tree = sample();
    EXPECT_TRUE(tree.remove(Product(10)));
    EXPECT_TRUE(tree.find(Product(10)).expired());
    EXPECT_EQ(tree.size(), 5u);
    const double expected[]{25, 50, 60, 65, 75};
    expectPrices(tree.select(AllProducts{}), expected, 5);
}

TEST(Tree, RemovesNodeWithOneChildAndMaintainsOrder) {
    auto tree = sample();
    EXPECT_TRUE(tree.remove(Product(25)));
    EXPECT_EQ(tree.size(), 5u);
    const double expected[]{10, 50, 60, 65, 75};
    expectPrices(tree.select(AllProducts{}), expected, 5);
}

TEST(Tree, TwoChildRemovalPreservesSuccessorAndItsRightChild) {
    auto tree = sample();
    const auto old_root = tree.find(Product(50));
    const auto successor = tree.find(Product(60));
    EXPECT_TRUE(tree.remove(Product(50)));
    EXPECT_TRUE(old_root.expired());
    EXPECT_FALSE(successor.expired());
    EXPECT_EQ(tree.size(), 5u);
    const double expected[]{10, 25, 60, 65, 75};
    expectPrices(tree.select(AllProducts{}), expected, 5);
}

TEST(Tree, AbsentRemovalLeavesSizeUnchanged) {
    auto tree = sample();
    EXPECT_FALSE(tree.remove(Product(99)));
    EXPECT_EQ(tree.size(), 6u);
}

TEST(Variant3, StrictPriceThresholdAndOrderedResults) {
    const auto tree = sample();
    const double expected[]{10, 25, 50};
    expectPrices(tree.select(PriceBelow(60)), expected, 3);
    EXPECT_TRUE(tree.select(PriceBelow(10)).empty());
    EXPECT_EQ(tree.select(AllProducts{}).size(), 6u);
}

TEST(Tree, SelectVisitsEveryRecordOnceWithoutMutation) {
    class CountingCriterion final : public Criterion {
    public:
        bool matches(const Product&) const override {
            ++calls;
            return false;
        }
        mutable std::size_t calls = 0;
    } criterion;
    const auto tree = sample();
    EXPECT_TRUE(tree.select(criterion).empty());
    EXPECT_EQ(criterion.calls, tree.size());
    EXPECT_EQ(tree.height(), 4u);
    const double expected[]{10, 25, 50, 60, 65, 75};
    expectPrices(tree.select(AllProducts{}), expected, 6);
}

TEST(Selection, IndependentCopyRetainsExpiredSlot) {
    auto tree = sample();
    auto selection = tree.select(PriceBelow(30));
    Selection copy;
    copy = selection;
    EXPECT_NE(&copy[0], &selection[0]);
    selection.push(selection[0]);
    EXPECT_EQ(copy.size(), 2u);
    EXPECT_EQ(selection.size(), 3u);
    EXPECT_TRUE(tree.remove(Product(10)));
    EXPECT_TRUE(copy[0].expired());
    EXPECT_TRUE(selection[0].expired());
    std::ostringstream stream;
    stream << copy;
    EXPECT_NE(stream.str().find("[expired]"), std::string::npos);
}

TEST(Selection, MoveTransfersContentsAndResetsCapacity) {
    const auto tree = sample();
    auto source = tree.select(AllProducts{});
    Selection moved(std::move(source));
    EXPECT_TRUE(source.empty());
    EXPECT_EQ(source.capacity(), 0u);
    Selection assigned;
    assigned = std::move(moved);
    EXPECT_TRUE(moved.empty());
    EXPECT_EQ(assigned.size(), 6u);
    EXPECT_THROW(static_cast<void>(assigned[6]), std::out_of_range);
}

TEST(Tree, MoveEmptiesSourceAndReleasesPreviouslyOwnedRecords) {
    auto source = sample();
    ProductTree destination;
    destination.insert(Product(11));
    const auto old = destination.find(Product(11));
    destination = std::move(source);
    EXPECT_TRUE(old.expired());
    EXPECT_EQ(source.size(), 0u);
    EXPECT_EQ(source.height(), 0u);
    EXPECT_TRUE(source.insert(Product(11)));
    EXPECT_EQ(destination.size(), 6u);
}

TEST(Tree, LiveCounterTracksDeletionAndScopeExit) {
    ASSERT_EQ(Product::liveCount(), 0u);
    Selection selection;
    {
        auto tree = sample();
        selection = tree.select(AllProducts{});
        EXPECT_EQ(Product::liveCount(), 6u);
        EXPECT_TRUE(tree.remove(Product(60)));
        EXPECT_EQ(Product::liveCount(), 5u);
    }
    EXPECT_EQ(Product::liveCount(), 0u);
    EXPECT_TRUE(selection[0].expired());
}

TEST(Tree, EmptySelectionAndSingleRootRemoval) {
    ProductTree tree;
    EXPECT_TRUE(tree.select(AllProducts{}).empty());
    EXPECT_TRUE(tree.insert(Product(1)));
    EXPECT_TRUE(tree.remove(Product(1)));
    EXPECT_EQ(tree.height(), 0u);
}
