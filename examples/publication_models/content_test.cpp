#include "content.hpp"

#include <gtest/gtest.h>
#include <munin/event_context.hpp>
#include <munin/render_surface.hpp>
#include <terminalpp/virtual_key.hpp>

TEST(the_publication_example, updates_the_title_and_roster_while_typing)
{
    room_page page;
    auto content = page.content([] {});
    content->set_size({80, 10});
    content->set_focus();
    page.prompt->set_focus();
    munin::event_context context;
    content->event(
        terminalpp::virtual_key{terminalpp::vk::lowercase_t}, context);
    auto cursor = page.prompt->get_cursor_position();
    int outcomes = 0;
    page.reject->on_click.connect([&] { ++outcomes; });
    page.room->set({"Hall", {"Carol"}});
    EXPECT_EQ(0, outcomes);
    EXPECT_TRUE(page.prompt->has_focus());
    EXPECT_EQ("t", to_string(page.prompt->get_text()));
    EXPECT_EQ(cursor, page.prompt->get_cursor_position());
    terminalpp::canvas canvas({80, 10});
    munin::render_surface surface(canvas);
    content->draw(surface, {{}, content->get_size()});
    EXPECT_EQ("Hall (1)", page.title->to_json()["title"]);
    EXPECT_EQ(terminalpp::element('C').glyph_, canvas[1][1].glyph_);
    page.reject->on_click();
    page.reject->on_click();
    EXPECT_EQ(2, outcomes);
    EXPECT_EQ(2, *page.rejections->snapshot());
}
