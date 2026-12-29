#include "content.hpp"

#include <gtest/gtest.h>
#include <munin/event_context.hpp>
#include <munin/mouse_event.hpp>
#include <munin/render_surface.hpp>

TEST(the_list_models_example, only_the_first_two_lists_share_selection)
{
    auto page = make_content([] {});
    page->set_size({50, 4});
    terminalpp::canvas canvas({50, 4});
    munin::render_surface surface(canvas);
    munin::event_context context;
    page->event(
        terminalpp::mouse::event{
            .action_ = terminalpp::mouse::event_type::left_button_down,
            .position_ = {1, 1}
    },
        context);
    page->draw(surface, {{}, page->get_size()});
    using terminalpp::graphics::polarity;
    EXPECT_EQ(polarity::negative, canvas[0][1].attribute_.polarity_);
    EXPECT_EQ(polarity::negative, canvas[10][1].attribute_.polarity_);
    EXPECT_EQ(polarity::positive, canvas[20][1].attribute_.polarity_);
    page->event(
        munin::mouse_event{
            munin::mouse_event_type::click,
            {35, 1},
            terminalpp::mouse::button::left
    },
        context);
    page->draw(surface, {{}, page->get_size()});
    for (auto x : {0, 10, 20})
    {
        EXPECT_EQ(' ', canvas[x][1]);
        EXPECT_EQ(terminalpp::element('O').glyph_, canvas[x][0].glyph_);
        EXPECT_EQ(
            x == 20 ? polarity::positive : polarity::negative,
            canvas[x][0].attribute_.polarity_);
    }
}
