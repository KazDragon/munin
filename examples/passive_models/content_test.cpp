#include "content.hpp"

#include <boost/asio/io_context_strand.hpp>
#include <gtest/gtest.h>
#include <munin/background_animator.hpp>
#include <munin/event_context.hpp>
#include <munin/mouse_event.hpp>
#include <munin/render_surface.hpp>

TEST(
    the_passive_models_example,
    updates_the_frame_image_rule_and_status_together)
{
    boost::asio::io_context io;
    boost::asio::io_context::strand strand(io);
    munin::background_animator timer(strand);
    bool quit = false;
    auto page = make_content(timer, [&] { quit = true; });
    page->set_size({60, 17});
    terminalpp::canvas canvas({60, 17});
    munin::render_surface surface(canvas);
    munin::event_context context;
    auto click = [&](terminalpp::point at) {
        page->event(
            munin::mouse_event{
                munin::mouse_event_type::click,
                at,
                terminalpp::mouse::button::left},
            context);
        page->draw(surface, {{}, page->get_size()});
    };
    click({3, 6});
    EXPECT_EQ(terminalpp::element('W'), canvas[11][0]);
    EXPECT_EQ(terminalpp::element('W'), canvas[0][16]);
    EXPECT_EQ(terminalpp::element('='), canvas[22][12]);
    EXPECT_EQ(terminalpp::element('A'), canvas[27][5]);
    click({56, 6});
    EXPECT_EQ(terminalpp::element('D'), canvas[11][0]);
    EXPECT_EQ(terminalpp::element('D'), canvas[0][16]);
    EXPECT_EQ(terminalpp::element('-'), canvas[22][12]);
    EXPECT_EQ(terminalpp::element(' '), canvas[27][5]);
    EXPECT_FALSE(quit);
    click({57, 14});
    EXPECT_TRUE(quit);
}
