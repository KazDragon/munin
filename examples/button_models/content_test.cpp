#include "content.hpp"

#include <gtest/gtest.h>
#include <munin/event_context.hpp>
#include <munin/mouse_event.hpp>
#include <munin/render_surface.hpp>

TEST(the_button_models_example, either_toggle_and_the_action_update_both_views)
{
    bool quit = false;
    auto page = make_content([&] { quit = true; });
    page->set_size({36, 3});
    terminalpp::canvas canvas({36, 3});
    munin::render_surface surface(canvas);
    munin::event_context context;
    auto check = [&](char mark, char action) {
        page->draw(surface, {{}, page->get_size()});
        EXPECT_EQ(mark, canvas[4][1]);
        EXPECT_EQ(mark, canvas[13][1]);
        EXPECT_EQ(action, canvas[action == 'S' ? 21 : 20][1]);
    };
    check(' ', 'S');
    page->event(
        terminalpp::mouse::event{
            .action_ = terminalpp::mouse::event_type::left_button_down,
            .position_ = {4, 1}
    },
        context);
    check('X', 'C');
    page->event(
        terminalpp::mouse::event{
            .action_ = terminalpp::mouse::event_type::left_button_down,
            .position_ = {13, 1}
    },
        context);
    check(' ', 'S');
    page->event(
        munin::mouse_event{
            munin::mouse_event_type::click,
            {22, 1},
            terminalpp::mouse::button::left
    },
        context);
    check('X', 'C');
    EXPECT_FALSE(quit);
    page->event(
        munin::mouse_event{
            munin::mouse_event_type::click,
            {31, 1},
            terminalpp::mouse::button::left
    },
        context);
    EXPECT_TRUE(quit);
}
