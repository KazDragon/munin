#include "content.hpp"

#include "fake/channel.hpp"

#include <gtest/gtest.h>
#include <munin/window.hpp>
#include <terminalpp/mouse.hpp>
TEST(scrolling_models, clicking_one_track_moves_only_its_reader)
{
    readers demo;
    fake_channel channel;
    terminalpp::terminal terminal{channel};
    munin::window window{terminal, demo.make_content([] {})};
    terminalpp::canvas canvas({80, 20});
    window.repaint(canvas);
    auto a = demo.left->get_vertical_range();
    auto b = demo.right->get_vertical_range();
    EXPECT_LT(demo.left->get_size().width_, demo.right->get_size().width_);
    auto click = [&](int x, int y) {
        using action = terminalpp::mouse::event_type;
        window.event(
            terminalpp::mouse::event{
                action::left_button_down, {x, y}
        });
        window.event(
            terminalpp::mouse::event{
                action::button_up, {x, y}
        });
    };
    click(79, 12);
    EXPECT_EQ(b->snapshot()->offset, 1);
    EXPECT_EQ(a->snapshot()->offset, 0);
    b->set_offset(b->snapshot()->maximum_offset());
    window.repaint(canvas);
    click(79, 0);
    EXPECT_EQ(b->snapshot()->offset, b->snapshot()->maximum_offset() - 1);
    auto size = demo.source->snapshot()->size();
    click(10, 18);
    EXPECT_EQ(demo.source->snapshot()->size(), size + 1);
    click(40, 18);
    EXPECT_TRUE(demo.source->snapshot()->empty());
    EXPECT_EQ(b->snapshot()->offset, 0);
}
