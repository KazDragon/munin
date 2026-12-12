#include "container_test.hpp"
#include "redraw.hpp"

using testing::Return;

TEST_F(
    a_container_with_one_component,
    requests_redraws_relative_to_component_position_when_subcomponent_requests_redraws)
{
    static auto const redraw_region = terminalpp::rectangle{
        {0,  0},
        {10, 5}
    };
    static auto const component_position = terminalpp::point{2, 3};

    container_.on_redraw.connect([](auto const &redraw_regions) {
        static auto const expected_redraw_region = terminalpp::rectangle{
            {2,  3},
            {10, 5}
        };
        assert_equivalent_redraw_regions(
            redraw_regions, {expected_redraw_region});
    });

    EXPECT_CALL(*component_, do_get_position())
        .WillRepeatedly(Return(component_position));

    component_->on_redraw({redraw_region});

    ASSERT_EQ(1, redraw_count_);
}

TEST_F(
    a_container_with_one_component,
    does_not_emit_redraw_event_when_removed_component_emits_redraw_event)
{
    EXPECT_CALL(*component_, do_get_position())
        .WillRepeatedly(Return(terminalpp::point(0, 0)));

    container_.remove_component(component_);

    component_->on_redraw({});

    ASSERT_EQ(0, redraw_count_);
}

#include <munin/image.hpp>
#include <munin/render_surface.hpp>
#include <terminalpp/canvas.hpp>
TEST(container_background, moving_and_removing_a_child_restores_uncovered_cells)
{
    munin::container group;
    group.set_size({6, 1});
    group.set_background('.');
    terminalpp::canvas canvas{
        {6, 1}
    };
    munin::render_surface surface{canvas};
    auto label = munin::make_image("X");
    label->set_size({1, 1});
    group.add_component(label);
    group.draw(surface);
    EXPECT_EQ(canvas[0][0], terminalpp::element{'X'});
    label->set_position({3, 0});
    group.draw(surface);
    EXPECT_EQ(canvas[0][0], terminalpp::element{'.'});
    EXPECT_EQ(canvas[3][0], terminalpp::element{'X'});
    bool invalidated = false;
    group.on_redraw.connect([&](auto const &) { invalidated = true; });
    group.remove_component(label);
    EXPECT_TRUE(invalidated);
    group.draw(surface);
    EXPECT_EQ(canvas[3][0], terminalpp::element{'.'});
}
