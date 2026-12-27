#include "viewport_test.hpp"

#include <munin/event_context.hpp>
#include <terminalpp/mouse.hpp>
#include <terminalpp/virtual_key.hpp>

TEST_F(
    a_viewport, publishes_both_axes_before_notifying_and_clamps_manual_scroll)
{
    terminalpp::extent extent{20, 12};
    ON_CALL(*tracked_component_, do_get_preferred_size())
        .WillByDefault(testing::ReturnPointee(&extent));
    ON_CALL(*tracked_component_, do_get_cursor_state())
        .WillByDefault(testing::Return(true));
    auto x = viewport_->get_horizontal_range();
    auto y = viewport_->get_vertical_range();
    EXPECT_NE(x, y);
    viewport_->set_size({8, 5});
    EXPECT_EQ(*x->snapshot(), (munin::range_state{20, 8, 0}));
    EXPECT_EQ(*y->snapshot(), (munin::range_state{12, 5, 0}));
    x->set_offset(9);
    y->set_offset(4);
    EXPECT_EQ(viewport_->get_anchor_bounds().origin_, terminalpp::point(9, 4));
    EXPECT_FALSE(viewport_->get_cursor_state());
    munin::event_context context;
    EXPECT_CALL(*tracked_component_, do_event(testing::_, testing::_))
        .WillOnce([](std::any const &event, auto &) {
            EXPECT_EQ(
                std::any_cast<terminalpp::mouse::event>(event).position_,
                terminalpp::point(10, 6));
        });
    viewport_->event(
        terminalpp::mouse::event{
            terminalpp::mouse::event_type::left_button_down, {1, 2}
    },
        context);
    int events = 0;
    auto connection = x->observe([&] { EXPECT_EQ(y->snapshot()->offset, 2); });
    auto anchor = viewport_->on_anchor_bounds_changed.connect([&] {
        ++events;
        EXPECT_EQ(
            viewport_->get_anchor_bounds().origin_, terminalpp::point(3, 2));
    });
    extent = {11, 7};
    tracked_component_->on_preferred_size_changed();
    EXPECT_EQ(events, 1);
    connection.disconnect();
    anchor.disconnect();
    ON_CALL(*tracked_component_, do_get_cursor_position())
        .WillByDefault(testing::Return(terminalpp::point{1, 1}));
    tracked_component_->on_cursor_position_changed();
    EXPECT_TRUE(viewport_->get_cursor_state());
    EXPECT_EQ(viewport_->get_anchor_bounds().origin_, terminalpp::point(1, 1));
}
TEST_F(a_viewport, binds_independent_ranges_and_detaches_old_sources)
{
    ON_CALL(*tracked_component_, do_get_preferred_size())
        .WillByDefault(testing::Return(terminalpp::extent{10, 10}));

    auto y = munin::make_bounded_range({20, 5, 8});
    viewport_ | munin::with_vertical_range{y};
    viewport_->set_size({4, 4});
    EXPECT_EQ(*y->snapshot(), (munin::range_state{10, 4, 6}));
    auto next = munin::make_bounded_range(*y->snapshot());
    viewport_->set_vertical_range(next);
    y->set_offset(0);
    EXPECT_EQ(viewport_->get_anchor_bounds().origin_.y_, 6);
    EXPECT_THROW(viewport_->set_horizontal_range(next), std::invalid_argument);
    EXPECT_THROW(viewport_->set_vertical_range(nullptr), std::invalid_argument);
    viewport_->set_size({4, 0});
    EXPECT_EQ(next->snapshot()->offset, 0);
    EXPECT_EQ(next->snapshot()->maximum_offset(), 10);
    viewport_.reset();
    next->set({8, 4, 2});
}

TEST_F(
    a_viewport,
    page_down_moves_the_cursor_once_and_publishes_only_the_vertical_offset)
{
    ON_CALL(*tracked_component_, do_get_preferred_size())
        .WillByDefault(testing::Return(terminalpp::extent{10, 10}));
    terminalpp::point cursor{1, 1};
    ON_CALL(*tracked_component_, do_get_cursor_position())
        .WillByDefault(testing::ReturnPointee(&cursor));
    viewport_->set_size({3, 3});
    EXPECT_CALL(
        *tracked_component_, do_set_cursor_position(terminalpp::point(1, 4)))
        .WillOnce([&](auto position) {
            cursor = position;
            tracked_component_->on_cursor_position_changed();
        });
    int publications = 0;
    auto vertical =
        viewport_->get_vertical_range()->observe([&] { ++publications; });
    auto horizontal =
        viewport_->get_horizontal_range()->observe([] { ADD_FAILURE(); });
    munin::event_context context;
    viewport_->event(
        terminalpp::virtual_key{
            terminalpp::vk::pgdn, terminalpp::vk_modifier::none, 1},
        context);
    EXPECT_EQ(publications, 1);
    EXPECT_EQ(viewport_->get_vertical_range()->snapshot()->offset, 2);
}
TEST_F(a_viewport, anchors_logical_rows_only_on_explicit_vertical_navigation)
{
    struct anchor final : munin::viewport::vertical_anchor
    {
        int row = 0;
        int scale = 1;
        void remember(terminalpp::coordinate_type offset) override
        {
            row = offset / scale;
        }
        terminalpp::coordinate_type resolve() const override
        {
            return row * scale;
        }
    };
    terminalpp::extent extent{10, 12};
    ON_CALL(*tracked_component_, do_get_preferred_size())
        .WillByDefault(testing::ReturnPointee(&extent));
    auto strategy = std::make_unique<anchor>();
    auto &policy = *strategy;
    viewport_->set_vertical_anchor(std::move(strategy));
    viewport_->set_size({5, 4});
    auto range = viewport_->get_vertical_range();
    range->set_offset(4);
    EXPECT_EQ(policy.row, 4);
    viewport_->set_size({5, 14});
    EXPECT_EQ(*range->snapshot(), (munin::range_state{12, 14, 0}));
    viewport_->get_horizontal_range()->set_offset(2);
    EXPECT_EQ(policy.row, 4);
    policy.scale = 2;
    viewport_->set_size({5, 3});
    EXPECT_EQ(range->snapshot()->offset, 8);
    viewport_->set_vertical_anchor(nullptr);
    range->set_offset(3);
    viewport_->set_size({5, 4});
    EXPECT_EQ(range->snapshot()->offset, 3);
}
