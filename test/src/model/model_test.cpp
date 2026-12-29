#include <gtest/gtest.h>
#include <munin/constant_model.hpp>
#include <munin/value_model.hpp>

TEST(a_constant_model, owns_a_stable_value_without_subscribers)
{
    auto source = munin::make_constant_model(7);
    EXPECT_FALSE(source->observe([] {}).connected());
    EXPECT_EQ(7, *source->snapshot());
    EXPECT_EQ(source->snapshot(), source->snapshot());
}

TEST(a_value_model, publishes_every_assignment_and_preserves_old_snapshots)
{
    struct value
    {
        int n;
    };
    auto source = munin::make_model(value{1});
    auto old = source->snapshot();
    std::vector<int> seen;
    auto connection =
        source->observe([&] { seen.push_back(source->snapshot()->n); });
    source->set({2});
    source->set({2});
    connection.disconnect();
    source->set({3});
    source.reset();
    EXPECT_EQ(1, old->n);
    EXPECT_EQ((std::vector<int>{2, 2}), seen);
}

TEST(a_throwing_observer, cancels_nested_writes_and_allows_later_publication)
{
    auto source = munin::make_model(0);
    auto connection = source->observe([&] {
        source->set(2);
        throw std::runtime_error("observer");
    });
    EXPECT_THROW(source->set(1), std::runtime_error);
    EXPECT_EQ(1, *source->snapshot());
    connection.disconnect();
    source->set(3);
    EXPECT_EQ(3, *source->snapshot());
}

TEST(a_value_model, completes_each_publication_before_nested_writes)
{
    auto source = munin::make_model(0);
    std::vector<int> seen;
    auto first = source->observe([&] {
        if (*source->snapshot() == 1) source->set(2);
    });
    auto second = source->observe([&] { seen.push_back(*source->snapshot()); });
    source->set(1);
    EXPECT_EQ((std::vector<int>{1, 2}), seen);
}
