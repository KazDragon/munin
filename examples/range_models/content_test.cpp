#include "content.hpp"

#include "fake/channel.hpp"

#include <gtest/gtest.h>
#include <munin/window.hpp>
#include <terminalpp/mouse.hpp>

TEST(the_range_example, frames_the_document_and_pages_only_on_track_clicks)
{
    auto pane = make_document();
    auto content = make_content(pane, [] {});
    fake_channel channel;
    terminalpp::terminal terminal{channel};
    munin::window window{terminal, content};
    terminalpp::canvas canvas({40, 24});
    window.repaint(canvas);
    auto range = pane->get_vertical_range();
    EXPECT_EQ(range->snapshot()->visible_span, 19);
    EXPECT_EQ(pane->get_horizontal_range()->snapshot()->visible_span, 38);
    for (int x : {0, 39})
        for (int y : {0, 20})
            EXPECT_NE(canvas[x][y].glyph_, terminalpp::glyph(' '));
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
    click(39, 1);
    click(39, 20);
    click(38, 10);
    EXPECT_EQ(range->snapshot()->offset, 0);
    click(39, 10);
    EXPECT_EQ(range->snapshot()->offset, 19);
    click(39, 1);
    EXPECT_EQ(range->snapshot()->offset, 0);
    range->set_offset(180);
    click(39, 19);
    EXPECT_EQ(range->snapshot()->offset, 181);
    terminalpp::canvas smaller({40, 12});
    window.repaint(smaller);
    click(39, 1);
    EXPECT_EQ(range->snapshot()->offset, 174);
}
