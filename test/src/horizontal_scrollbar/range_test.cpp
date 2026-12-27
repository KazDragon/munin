#include <gtest/gtest.h>
#include <munin/detail/border_glyphs.hpp>
#include <munin/event_context.hpp>
#include <munin/horizontal_scrollbar.hpp>
#include <munin/render_surface.hpp>
#include <terminalpp/mouse.hpp>

#include <limits>
TEST(
    a_bound_horizontal_scrollbar,
    follows_replacements_without_generating_intent)
{
    auto source = munin::make_bounded_range({0, 4, 10});
    auto bar = munin::make_horizontal_scrollbar_with_range(source);
    bar->set_size({5, 1});
    int clicks = 0;
    bar->on_scroll_right.connect([&] { ++clicks; });
    munin::event_context context;
    auto click = [&] {
        bar->event(
            terminalpp::mouse::event{
                terminalpp::mouse::event_type::left_button_down, {1, 0}
        },
            context);
    };
    click();
    click();
    EXPECT_EQ(clicks, 2);
    EXPECT_EQ(source->snapshot()->offset, 0);
    auto other = munin::make_bounded_range(*source->snapshot());
    bar | munin::with_range(other);
    source->set_offset(6);
    click();
    EXPECT_EQ(clicks, 3);
    other->set_offset(6);
    click();
    EXPECT_EQ(clicks, 3);
    bar->set_slider_position(6, 6);
    other->set_offset(0);
    click();
    EXPECT_EQ(clicks, 3);
    EXPECT_THROW(bar->set_range(nullptr), std::invalid_argument);
    bar->set_range(other);
    bar.reset();
    other->set_offset(2);
}

TEST(a_bound_horizontal_scrollbar, projects_large_ranges_onto_short_tracks)
{
    auto const maximum =
        std::numeric_limits<terminalpp::coordinate_type>::max();
    auto source = munin::make_bounded_range({maximum - 2, 1, maximum});
    auto bar = munin::make_horizontal_scrollbar_with_range(source);
    terminalpp::canvas canvas({5, 1});
    munin::render_surface surface{canvas};
    auto check = [&](int length, int expected) {
        bar->set_size({length, 1});
        bar->draw(surface, {{}, bar->get_size()});
        for (int cell = 0; cell < length; ++cell)
        {
            using namespace munin::detail::border::unicode;
            EXPECT_EQ(
                canvas[cell][0].glyph_,
                cell == expected ? cross : horizontal_beam);
        }
    };
    check(1, 0);
    check(2, 1);
    check(5, 3);
    source->set_offset(maximum);
    check(5, 4);
    bar->set_size({});
    int clicks = 0;
    bar->on_scroll_right.connect([&] { ++clicks; });
    munin::event_context context;
    bar->event(
        terminalpp::mouse::event{
            terminalpp::mouse::event_type::left_button_down, {1, 1}
    },
        context);
    EXPECT_EQ(clicks, 0);
}
