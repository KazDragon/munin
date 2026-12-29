#include <gtest/gtest.h>
#include <munin/detail/border_glyphs.hpp>
#include <munin/image.hpp>
#include <munin/render_surface.hpp>
#include <munin/scroll_frame.hpp>
#include <munin/scroll_pane.hpp>

TEST(
    a_range_bound_pane,
    draws_the_same_interval_as_both_sliders_after_rebinding_and_shrink)
{
    using namespace munin::detail::border::unicode;
    auto content = munin::make_image(
        std::vector<terminalpp::string>{"abcd", "efgh", "ijkl", "mnop"});
    auto pane = munin::make_scroll_pane(content);
    auto second = munin::make_scroll_pane(munin::make_image("abcd"));
    pane->set_size({4, 4});
    second->set_size({4, 4});
    auto x = pane->get_horizontal_range();
    auto y = pane->get_vertical_range();
    x->set_offset(2);
    y->set_offset(2);
    EXPECT_EQ(second->get_horizontal_range()->snapshot()->offset, 0);
    terminalpp::canvas canvas({4, 4});
    munin::render_surface surface{canvas};
    auto draw = [&] {
        pane->draw(
            surface,
            {
                {},
                {4, 4}
        });
    };
    draw();
    EXPECT_EQ(canvas[1][1].glyph_, terminalpp::glyph('k'));
    EXPECT_EQ(canvas[2][3].glyph_, cross);
    EXPECT_EQ(canvas[3][2].glyph_, cross);
    auto replacement = munin::make_bounded_range(*x->snapshot());
    pane | munin::with_horizontal_range{replacement};
    x->set_offset(0);
    draw();
    EXPECT_EQ(canvas[1][1].glyph_, terminalpp::glyph('k'));
    replacement->set_offset(0);
    pane->draw(
        surface,
        {
            {1, 1},
            {1, 1}
    });
    EXPECT_EQ(canvas[1][1].glyph_, terminalpp::glyph('i'));
    draw();
    EXPECT_EQ(canvas[1][1].glyph_, terminalpp::glyph('i'));
    EXPECT_EQ(canvas[1][3].glyph_, cross);
    content->set_content(std::vector<terminalpp::string>{"ab", "cd"});
    draw();
    EXPECT_EQ(y->snapshot()->offset, 0);
    EXPECT_EQ(canvas[1][1].glyph_, terminalpp::glyph('a'));
    EXPECT_EQ(canvas[1][3].glyph_, horizontal_beam);
    EXPECT_EQ(canvas[3][1].glyph_, vertical_beam);
}
TEST(range_factories, connect_the_supplied_axes)
{
    auto x = munin::make_bounded_range();
    auto y = munin::make_bounded_range();
    auto view =
        munin::make_viewport_with_ranges(munin::make_image("abc"), x, y);
    auto frame = munin::make_scroll_frame_with_ranges(x, y);
    EXPECT_EQ(view->get_vertical_range(), y);
    auto pane = munin::make_scroll_pane_with_ranges(
        munin::make_image("abc"),
        munin::make_bounded_range(),
        munin::make_bounded_range());
    pane->set_size({4, 4});
    EXPECT_EQ(pane->get_horizontal_range()->snapshot()->maximum_offset(), 1);
}
