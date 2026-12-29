#include "content.hpp"

#include <gtest/gtest.h>
#include <munin/event_context.hpp>
#include <munin/mouse_event.hpp>
#include <munin/render_surface.hpp>
#include <terminalpp/canvas.hpp>

using namespace terminalpp::literals;

TEST(
    the_brush_example,
    changes_the_tiled_pattern_and_quits_from_the_resized_corner)
{
    int exits = 0;
    auto page = make_content([&] { ++exits; });
    page->set_size({50, 15});
    munin::event_context context;
    auto click = [&](terminalpp::point point) {
        page->event(
            munin::mouse_event{
                munin::mouse_event_type::click,
                point,
                terminalpp::mouse::button::left},
            context);
    };
    auto check = [&](terminalpp::element expected) {
        terminalpp::canvas canvas(page->get_size());
        munin::render_surface surface{canvas};
        page->draw(surface, {{}, page->get_size()});
        EXPECT_EQ(expected, canvas[12][1]);
        EXPECT_EQ(expected, canvas[page->get_size().width_ - 13][9]);
    };
    check(' ');
    click({3, 5});
    check(R"(\[1X)"_ete);
    click({45, 5});
    check(R"(\[2Y)"_ete);
    page->set_size({60, 17});
    check(R"(\[2Y)"_ete);
    click({47, 13});
    EXPECT_EQ(0, exits);
    click({57, 15});
    EXPECT_EQ(1, exits);
}
