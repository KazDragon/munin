#include "content.hpp"

#include "fake/channel.hpp"

#include <gtest/gtest.h>
#include <munin/window.hpp>
#include <terminalpp/terminal.hpp>
using namespace terminalpp::literals;
TEST(live_transcript, updates_both_panes_without_displacing_a_command)
{
    fake_channel channel;
    terminalpp::terminal terminal{channel};
    live_transcript demo;
    auto page = demo.make_content([] {});
    munin::window window{terminal, page};
    terminalpp::canvas canvas({60, 14});
    window.repaint(canvas);
    demo.command->set_focus();
    demo.command->set_text("say hello"_ts);
    demo.command->set_caret_position(4);
    auto history = demo.history->get_vertical_range();
    auto live = demo.live->get_vertical_range();
    history->set_offset(2);
    window.repaint(canvas);
    auto cursor = page->get_cursor_position();
    auto check = [&] {
        window.repaint(canvas);
        EXPECT_TRUE(demo.command->has_focus());
        EXPECT_EQ("say hello"_ts, demo.command->get_text());
        EXPECT_EQ(4, demo.command->get_caret_position());
        EXPECT_EQ(cursor, page->get_cursor_position());
        EXPECT_EQ(live->snapshot()->maximum_offset(), live->snapshot()->offset);
    };
    demo.append();
    check();
    EXPECT_EQ(2, history->snapshot()->offset);
    demo.document->insert(0, "Earlier\n");
    check();
    EXPECT_EQ(3, history->snapshot()->offset);
    demo.document->replace("new");
    check();
    EXPECT_EQ(0, history->snapshot()->offset);
    demo.document->clear();
    check();
    demo.append();
    check();
    demo.command->insert_text("a ");
    EXPECT_EQ("say a hello"_ts, demo.command->get_text());
}
