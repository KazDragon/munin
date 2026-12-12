#include <gtest/gtest.h>
#include <munin/compass_layout.hpp>
#include <munin/edit.hpp>
#include <munin/event_context.hpp>
#include <munin/grid_layout.hpp>
#include <munin/scroll_pane.hpp>
#include <munin/view.hpp>
#include <terminalpp/virtual_key.hpp>

namespace {

TEST(
    a_nested_view_hierarchy_containing_two_scroll_pane_wrapped_edits,
    moves_focus_to_the_second_edit_on_a_single_focus_next)
{
    auto const first_edit = munin::make_edit();
    auto const second_edit = munin::make_edit();
    auto const first_scroll_pane = munin::make_scroll_pane(first_edit);
    auto const second_scroll_pane = munin::make_scroll_pane(second_edit);

    auto const edits_container = munin::view(
        munin::make_grid_layout({1, 2}), first_scroll_pane, second_scroll_pane);

    auto const page = munin::view(
        munin::make_compass_layout(),
        munin::view(
            munin::make_compass_layout(),
            munin::view(
                munin::make_compass_layout(),
                edits_container,
                munin::compass_layout::heading::centre),
            munin::compass_layout::heading::south),
        munin::compass_layout::heading::centre);

    first_edit->set_focus();

    ASSERT_TRUE(first_edit->has_focus());
    ASSERT_FALSE(second_edit->has_focus());

    page->focus_next();

    ASSERT_FALSE(first_edit->has_focus());
    ASSERT_FALSE(first_scroll_pane->has_focus());
    ASSERT_TRUE(second_scroll_pane->has_focus());
    ASSERT_TRUE(second_edit->has_focus());
}

TEST(
    a_grid_view_containing_two_scroll_pane_wrapped_edits,
    moves_focus_to_the_second_edit_on_a_single_focus_next)
{
    auto const first_edit = munin::make_edit();
    auto const second_edit = munin::make_edit();
    auto const first_scroll_pane = munin::make_scroll_pane(first_edit);
    auto const second_scroll_pane = munin::make_scroll_pane(second_edit);

    auto const edits_container = munin::view(
        munin::make_grid_layout({1, 2}), first_scroll_pane, second_scroll_pane);

    first_edit->set_focus();

    ASSERT_TRUE(first_edit->has_focus());
    ASSERT_FALSE(second_edit->has_focus());

    edits_container->focus_next();

    ASSERT_FALSE(first_edit->has_focus());
    ASSERT_FALSE(first_scroll_pane->has_focus());
    ASSERT_TRUE(second_scroll_pane->has_focus());
    ASSERT_TRUE(second_edit->has_focus());
}

}  // namespace

TEST(view_composition, centred_padded_rows_preserve_focus_order)
{
    auto a = munin::make_edit(), b = munin::make_edit();
    auto form = munin::centred(
        munin::padded(munin::rows(a, munin::spacer({8, 1}), b), {2, 1}));
    EXPECT_EQ(form->get_preferred_size(), terminalpp::extent(12, 5));
    form->set_size({20, 9});
    form->set_focus();
    EXPECT_EQ(form->get_cursor_position(), terminalpp::point(6, 3));
    munin::event_context context;
    form->event(terminalpp::virtual_key{terminalpp::vk::ht}, context);
    EXPECT_TRUE(b->has_focus());
    EXPECT_EQ(form->get_cursor_position(), terminalpp::point(6, 5));
    form->set_size({8, 3});
    EXPECT_EQ(b->get_size(), terminalpp::extent(8, 1));
    EXPECT_TRUE(b->has_focus());
    auto pair = munin::columns(munin::spacer({3, 2}), munin::spacer({4, 1}));
    EXPECT_EQ(pair->get_preferred_size(), terminalpp::extent(7, 2));
}
