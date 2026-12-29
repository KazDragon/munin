#include "fake/channel.hpp"

#include <gtest/gtest.h>
#include <munin/brush.hpp>
#include <munin/edit.hpp>
#include <munin/grid_layout.hpp>
#include <munin/value_model.hpp>
#include <munin/view.hpp>
#include <munin/window.hpp>
#include <terminalpp/canvas.hpp>
#include <terminalpp/terminal.hpp>
using namespace terminalpp::literals;

TEST(
    a_window_with_two_brushes, repaints_live_content_without_disrupting_an_edit)
{
    fake_channel channel;
    terminalpp::terminal terminal{channel};
    auto pattern = munin::make_model(munin::brush_pattern{"A"_ts});
    auto first = munin::make_brush_from_model(pattern);
    auto second = munin::make_brush() | munin::with_model(pattern);
    auto edit = munin::make_edit();
    auto page =
        munin::view(munin::make_grid_layout({1, 3}), first, second, edit);
    munin::window window{terminal, page};
    terminalpp::canvas canvas({12, 6});
    window.repaint(canvas);
    edit->set_focus();
    edit->set_text("look at th"_ts);
    edit->set_caret_position(4);
    window.repaint(canvas);
    int requests = 0;
    window.on_repaint_request.connect([&] { ++requests; });
    pattern->set({"XY"_ts, "Z"_ts});
    EXPECT_GT(requests, 0);
    window.repaint(canvas);
    EXPECT_EQ(terminalpp::element('Y'), canvas[3][0]);
    EXPECT_EQ(terminalpp::element('Z'), canvas[3][3]);
    first->set_pattern({"XY"_ts, "Z"_ts});
    pattern->set({"#"_ts});
    window.repaint(canvas);
    EXPECT_EQ(terminalpp::element('Z'), canvas[3][1]);
    EXPECT_EQ(terminalpp::element('#'), canvas[3][3]);
    EXPECT_TRUE(edit->has_focus());
    EXPECT_EQ("look at th"_ts, edit->get_text());
    EXPECT_EQ(4, edit->get_caret_position());
}
