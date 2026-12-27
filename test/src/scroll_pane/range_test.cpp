#include <gtest/gtest.h>
#include <munin/detail/border_glyphs.hpp>
#include <munin/image.hpp>
#include <munin/render_surface.hpp>
#include <munin/scroll_frame.hpp>
#include <munin/scroll_pane.hpp>
#include <munin/text_area.hpp>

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

TEST(transcript_panes, preserve_history_while_following_live_text)
{
    auto doc = munin::make_multiline_text_document("aa\nbb\ncc\ndd\nee");
    auto live =
        munin::make_transcript_pane(munin::make_text_area_from_document(doc));
    auto area = munin::make_text_area_from_document(doc);
    auto history = munin::make_transcript_pane(area);
    live->set_size({8, 4});
    history->set_size({6, 4});
    auto y = history->get_vertical_range();
    auto tail = live->get_vertical_range();
    EXPECT_EQ(3, y->snapshot()->offset);
    y->set_offset(1);
    doc->append("\nff");
    EXPECT_EQ(4, tail->snapshot()->offset);
    EXPECT_EQ(1, y->snapshot()->offset);
    doc->insert(3, "xx\n");
    EXPECT_EQ(2, y->snapshot()->offset);
    terminalpp::canvas canvas({6, 4});
    munin::render_surface surface(canvas);
    history->draw(
        surface,
        {
            {},
            {6, 4}
    });
    EXPECT_EQ(terminalpp::glyph('b'), canvas[1][1].glyph_);
    history->set_size({10, 20});
    EXPECT_EQ(0, y->snapshot()->offset);
    history->set_size({6, 4});
    EXPECT_EQ(2, y->snapshot()->offset);
    doc->replace("a\nb\nc\nd");
    EXPECT_EQ(0, y->snapshot()->offset);
    EXPECT_EQ(2, tail->snapshot()->offset);
    doc->clear();
    history->draw(
        surface,
        {
            {},
            {6, 4}
    });
    EXPECT_EQ(terminalpp::glyph(' '), canvas[1][1].glyph_);
    doc->append("1\n2\n3");
    EXPECT_EQ(0, y->snapshot()->offset);
    y->set_offset(1);
    doc->append("\n4");
    EXPECT_EQ(2, y->snapshot()->offset);
    area->set_caret_position(0);
    EXPECT_EQ(0, y->snapshot()->offset);
}

TEST(transcript_panes, disconnect_from_retained_content_during_publication)
{
    auto doc = munin::make_multiline_text_document();
    std::shared_ptr<munin::scroll_pane> pane;
    auto observer = doc->observe([&] { pane.reset(); });
    auto area = munin::make_text_area_from_document(doc);
    auto count = area->on_redraw.num_slots();
    pane = munin::make_transcript_pane(area);
    pane->set_size({6, 4});
    doc->append("one");
    EXPECT_EQ(count, area->on_redraw.num_slots());
    doc->append("two");
    EXPECT_EQ(6, area->get_length());
}
TEST(transcript_panes, keep_a_wrapped_passage_across_widths_and_cursor_changes)
{
    auto doc = munin::make_multiline_text_document("abcdefghijklmnopqrstuvwx");
    auto area = munin::make_text_area_from_document(doc);
    auto pane = munin::make_transcript_pane(area);
    pane->set_size({6, 4});
    auto y = pane->get_vertical_range();
    y->set_offset(2);
    pane->set_focus();
    EXPECT_FALSE(pane->get_cursor_state());
    for (int pass = 0; pass < 3; ++pass)
    {
        pane->set_size({8, 4});
        EXPECT_EQ(1, y->snapshot()->offset);
        pane->set_size({6, 4});
        EXPECT_EQ(2, y->snapshot()->offset);
    }
    doc->insert(0, "1234");
    EXPECT_EQ(3, y->snapshot()->offset);
    doc->erase(12);
    EXPECT_EQ(3, y->snapshot()->offset);
    doc->erase(0);
    EXPECT_EQ(2, y->snapshot()->offset);
    area->set_caret_position(0);
    EXPECT_TRUE(pane->get_cursor_state());
    EXPECT_EQ(0, y->snapshot()->offset);
    area->set_caret_position(1);
    area->insert_text("a\nb\nc\nd");
    EXPECT_EQ(2, y->snapshot()->offset);
}
