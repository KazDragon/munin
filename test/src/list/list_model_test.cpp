#include <gtest/gtest.h>
#include <munin/list.hpp>
#include <munin/value_model.hpp>

using namespace terminalpp::literals;  // NOLINT

namespace {
using rows = std::vector<terminalpp::string>;
}

TEST(a_live_list, shares_items_but_reconciles_each_selection_before_callbacks)
{
    auto items = munin::make_model(rows{"one"_ts, "two"_ts});
    auto first = munin::make_list_from_model(items);
    auto second = munin::make_list() | munin::with_model(items);
    second->select_item(1);
    EXPECT_FALSE(first->get_selected_item_index());
    int changes = 0;
    first->on_item_changed.connect([&] {
        ++changes;
        if (changes == 1)
        {
            EXPECT_EQ(0, second->get_selected_item_index());
            EXPECT_EQ(0, second->to_json()["selected_item_index"]);
            EXPECT_EQ((terminalpp::extent{4, 1}), second->get_preferred_size());
            items->set({});
            EXPECT_EQ(0, second->get_selected_item_index());
        }
        else
        {
            EXPECT_FALSE(second->get_selected_item_index());
        }
    });
    items->set({"only"_ts});
    items->set({"again"_ts, "more"_ts});
    EXPECT_EQ(3, changes);
    EXPECT_FALSE(second->get_selected_item_index());
}

TEST(a_live_list, explicitly_shares_selection_including_repeated_events)
{
    auto items = munin::make_model(rows{"a"_ts, "b"_ts});
    auto selection = munin::make_model(std::optional<int>{1});
    auto first = munin::make_list_from_model(items)
               | munin::with_selection_model(selection);
    auto second = munin::make_list_from_model(items);
    second->set_selection_model(selection);
    EXPECT_EQ(1, second->get_selected_item_index());
    std::vector<std::optional<int>> observed;
    first->on_item_changed.connect([&] {
        observed.push_back(second->get_selected_item_index());
        EXPECT_EQ(first->get_selected_item_index(), observed.back());
        if (observed.size() == 1) second->select_item({});
    });
    first->select_item(1);
    second->select_item(0);
    EXPECT_EQ((std::vector<std::optional<int>>{1, std::nullopt, 0}), observed);
    EXPECT_EQ(0, *selection->snapshot());
}

TEST(a_live_list, replacement_only_reconciles_the_recipient)
{
    auto items = munin::make_model(rows{"a"_ts, "b"_ts});
    auto selection = munin::make_model(std::optional<int>{1});
    auto first = munin::make_list_from_model(items)
               | munin::with_selection_model(selection);
    auto second = munin::make_list_from_model(items)
                | munin::with_selection_model(selection);
    first->set_items(*items->snapshot());
    items->set({"c"_ts});
    EXPECT_EQ(1, first->get_selected_item_index());
    EXPECT_EQ(0, second->get_selected_item_index());
    items->set({"d"_ts, "e"_ts});
    EXPECT_EQ(0, second->get_selected_item_index());
    selection->set(1);
    EXPECT_EQ(1, second->get_selected_item_index());
    second->set_items({});
    EXPECT_FALSE(second->get_selected_item_index());
    EXPECT_EQ(1, first->get_selected_item_index());
}

TEST(a_live_list, replaces_equal_selection_and_handles_out_of_range_requests)
{
    auto first = munin::make_model(std::optional<int>{});
    auto second = munin::make_model(std::optional<int>{});
    munin::list list;
    list.set_items({"a"_ts, "b"_ts});
    list.set_selection_model(first);
    list.set_selection_model(second);
    EXPECT_THROW(list.set_selection_model(nullptr), std::invalid_argument);
    EXPECT_THROW(list.set_model(first), std::invalid_argument);
    first->set(0);
    EXPECT_FALSE(list.get_selected_item_index());
    second->set(2);
    EXPECT_EQ(1, list.get_selected_item_index());
    second->set(-1);
    EXPECT_FALSE(list.get_selected_item_index());
}

TEST(a_live_list, raw_setters_do_not_dispatch_to_a_subclass_model_hook)
{
    struct custom_list : munin::list
    {
        void do_set_model(std::shared_ptr<munin::model_base const>) override
        {
            ADD_FAILURE();
        }
    } list;
    auto setter = &munin::list::set_items;
    (list.*setter)({"row"_ts});
    EXPECT_EQ((terminalpp::extent{3, 1}), list.get_preferred_size());
}
