#include <gtest/gtest.h>
#include <munin/list.hpp>
#include <munin/publication_model.hpp>

TEST(a_publication, installs_all_projections_before_the_first_observer)
{
    auto root = munin::make_publication_model(1);
    std::shared_ptr<munin::model<int> const> first, second;
    std::vector<int> order;
    auto a = root->observe([&] {
        EXPECT_EQ(4, *first->snapshot());
        EXPECT_EQ(6, *second->snapshot());
        order.push_back(0);
    });
    first = munin::derive(root, [](int n) { return n * 2; });
    second = munin::derive(root, [](int n) { return n * 3; });
    auto old = first->snapshot();
    auto b = first->observe([&] {
        EXPECT_EQ(6, *second->snapshot());
        order.push_back(1);
    });
    auto c = second->observe([&] { order.push_back(2); });
    root->set(2);
    root->set(2);
    EXPECT_EQ(2, *old);
    EXPECT_EQ((std::vector<int>{0, 1, 2, 0}), order);
}

TEST(a_publication, keeps_the_previous_revision_when_preparation_fails)
{
    auto root = munin::make_publication_model(1);
    auto first = munin::derive(root, [](int i) { return i; });
    auto second = munin::derive(root, [](int i) {
        if (i == 2) throw std::runtime_error("projection");
        return i + 1;
    });
    int calls = 0;
    auto c = first->observe([&] { ++calls; });
    EXPECT_THROW(root->set(2), std::runtime_error);
    EXPECT_EQ(1, *root->snapshot());
    EXPECT_EQ(1, *first->snapshot());
    EXPECT_EQ(2, *second->snapshot());
    EXPECT_EQ(0, calls);
    root->set(3);
    EXPECT_EQ(3, *first->snapshot());
    EXPECT_EQ(1, calls);
}

TEST(
    a_projection, retains_equivalent_values_and_publishes_non_comparable_values)
{
    struct opaque
    {
        int i;
    };
    auto root = munin::make_publication_model(1);
    auto parity = munin::derive(
        root,
        [](int i) { return i; },
        [](int a, int b) { return a % 2 == b % 2; });
    auto data = munin::derive(root, [](int i) { return opaque{i}; });
    auto old = parity->snapshot();
    int calls = 0;
    auto c = data->observe([&] { ++calls; });
    root->set(3);
    EXPECT_EQ(old, parity->snapshot());
    root->set(4);
    root->set(4);
    EXPECT_EQ(4, *parity->snapshot());
    EXPECT_EQ(4, data->snapshot()->i);
    EXPECT_EQ(3, calls);
}

TEST(a_projection, retains_its_root_until_disposed_and_stops_evaluating)
{
    auto root = munin::make_publication_model(1);
    std::weak_ptr weak = root;
    int calls = 0;
    auto project = [&](int i) {
        ++calls;
        return i;
    };
    auto value = munin::derive(root, project);
    root.reset();
    EXPECT_FALSE(weak.expired());
    root = weak.lock();
    value.reset();
    root->set(2);
    EXPECT_EQ(1, calls);
    root.reset();
    EXPECT_TRUE(weak.expired());
    EXPECT_THROW((void)munin::derive(root, project), std::invalid_argument);
}

TEST(a_publication, discards_uninstalled_values_when_a_later_projection_throws)
{
    auto root = munin::make_publication_model(1);
    std::weak_ptr<int> candidate;
    auto first = munin::derive(root, [&](int i) {
        auto result = std::make_shared<int>(i);
        candidate = result;
        return result;
    });
    auto last = munin::derive(root, [](int i) {
        if (i == 2) throw std::runtime_error("invalid");
        return i;
    });
    EXPECT_THROW(root->set(2), std::runtime_error);
    EXPECT_TRUE(candidate.expired());
    EXPECT_EQ(1, **first->snapshot());
}

TEST(a_publication, retains_installed_values_after_an_observer_throws)
{
    auto root = munin::make_publication_model(1);
    auto value = munin::derive(root, [](int i) { return i * 2; });
    auto connection =
        root->observe([] { throw std::runtime_error("observer"); });
    EXPECT_THROW(root->set(2), std::runtime_error);
    EXPECT_EQ(4, *value->snapshot());
    connection.disconnect();
    root->set(3);
    EXPECT_EQ(6, *value->snapshot());
}

TEST(a_publication, synchronises_a_new_projection_during_notification)
{
    auto root = munin::make_publication_model(0);
    std::shared_ptr<munin::model<int> const> value;
    int calls = 0;
    auto connection = root->observe([&] {
        value = munin::derive(root, [](int i) { return i + 1; });
        auto subscription = value->observe([&] { ++calls; });
        EXPECT_EQ(2, *value->snapshot());
    });
    root->set(1);
    EXPECT_EQ(0, calls);
    connection.disconnect();
    root->set(2);
    EXPECT_EQ(1, calls);
}

TEST(
    a_derived_roster,
    reconciles_selections_before_refresh_and_releases_bindings)
{
    using rows = std::vector<terminalpp::string>;
    auto root = munin::make_publication_model(rows{"Alice", "Bob"});
    auto count = munin::derive(root, &rows::size);
    auto roster = munin::derive(root, [](rows const &items) { return items; });
    std::weak_ptr weak = roster;
    auto first = munin::make_list_from_model(roster);
    auto second = munin::make_list_from_model(roster);
    roster.reset();
    second->select_item(1);
    auto connection = count->observe([&] {
        EXPECT_FALSE(first->get_selected_item_index());
        EXPECT_EQ(0, second->get_selected_item_index());
    });
    root->set({"Carol"});
    connection.disconnect();
    first->set_items({"Carol"});
    EXPECT_FALSE(weak.expired());
    root->set({});
    EXPECT_FALSE(second->get_selected_item_index());
    second.reset();
    EXPECT_TRUE(weak.expired());
    root->set({"Bob"});
}
