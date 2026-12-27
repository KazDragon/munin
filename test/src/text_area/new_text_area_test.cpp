#include "assert_similar.hpp"
#include "redraw.hpp"
#include "text_area_test.hpp"
#include "../../../src/editor_view.hpp"

#include <munin/edit.hpp>
#include <munin/render_surface.hpp>
#include <munin/text_document.hpp>
#include <terminalpp/algorithm/for_each_in_region.hpp>
#include <terminalpp/string.hpp>

using namespace terminalpp::literals;  // NOLINT
using testing::ValuesIn;
using a_new_text_area = a_text_area;

TEST_F(a_new_text_area, has_zero_cursor_position)
{
    ASSERT_EQ(terminalpp::point(0, 0), text_area_.get_cursor_position());
}

TEST_F(a_new_text_area, has_cursor_enabled)
{
    ASSERT_TRUE(text_area_.get_cursor_state());
}

TEST_F(a_new_text_area, has_caret_position_zero)
{
    ASSERT_EQ(0, text_area_.get_caret_position());
}

TEST_F(a_new_text_area, has_length_zero)
{
    ASSERT_EQ(0, text_area_.get_length());
}

TEST_F(a_new_text_area, has_preferred_size_of_0x1)
{
    // The preferred size always has width of its current size, but it also
    // wants a line to put the cursor in.
    ASSERT_EQ(terminalpp::extent(0, 1), text_area_.get_preferred_size());
}

TEST_F(a_new_text_area, draws_only_spaces)
{
    text_area_.set_size({2, 2});
    fill_canvas({3, 3});

    munin::render_surface surface{canvas_};
    text_area_.draw(surface, {{}, text_area_.get_size()});

    assert_similar_canvas_block(
        {
            // clang-format off
          "  X"_ts,
          "  X"_ts,
          "XXX"_ts,
            // clang-format on
        },
        canvas_);
}

TEST_F(
    a_new_text_area,
    announces_cursor_position_change_when_inserting_text_at_the_caret)
{
    text_area_.set_size({2, 2});

    bool cursor_position_changed = false;
    text_area_.on_cursor_position_changed.connect(
        [&cursor_position_changed]() { cursor_position_changed = true; });

    text_area_.insert_text("a"_ts);

    ASSERT_TRUE(cursor_position_changed);
    ASSERT_EQ(terminalpp::point(1, 0), text_area_.get_cursor_position());
    ASSERT_EQ(1, text_area_.get_caret_position());
    ASSERT_EQ(terminalpp::extent(2, 1), text_area_.get_preferred_size());
    ASSERT_EQ(munin::text_area::text_index{1}, text_area_.get_length());
}

TEST_F(
    a_new_text_area,
    requests_a_redraw_and_draws_inserted_text_when_text_is_inserted)
{
    text_area_.set_size({2, 2});

    std::vector<terminalpp::rectangle> redraw_regions;

    text_area_.on_redraw.connect(append_regions_to_container(redraw_regions));

    text_area_.insert_text("b"_ts);

    ASSERT_FALSE(redraw_regions.empty());

    fill_canvas({3, 3});
    munin::render_surface surface{canvas_};

    for (auto const &region : redraw_regions)
    {
        text_area_.draw(surface, region);
    }

    assert_similar_canvas_block(
        {
            // clang-format off
          "b X"_ts,
          "  X"_ts,
          "XXX"_ts,
            // clang-format on
        },
        canvas_);
}

TEST_F(a_new_text_area, flows_long_text_into_the_next_line)
{
    text_area_.set_size({2, 2});

    std::vector<terminalpp::rectangle> redraw_regions;

    text_area_.on_redraw.connect(append_regions_to_container(redraw_regions));

    text_area_.insert_text("cde"_ts);

    ASSERT_FALSE(redraw_regions.empty());

    fill_canvas({3, 3});
    munin::render_surface surface{canvas_};

    for (auto const &region : redraw_regions)
    {
        text_area_.draw(surface, region);
    }

    assert_similar_canvas_block(
        {
            // clang-format off
          "cdX"_ts,
          "e X"_ts,
          "XXX"_ts,
            // clang-format on
        },
        canvas_);
}

TEST_F(a_new_text_area, flows_newlines_when_drawing_text)
{
    text_area_.set_size({2, 2});

    std::vector<terminalpp::rectangle> redraw_regions;

    text_area_.on_redraw.connect(append_regions_to_container(redraw_regions));

    text_area_.insert_text("c\nde"_ts);

    ASSERT_FALSE(redraw_regions.empty());

    fill_canvas({3, 3});
    munin::render_surface surface{canvas_};

    for (auto const &region : redraw_regions)
    {
        text_area_.draw(surface, region);
    }

    assert_similar_canvas_block(
        {
            // clang-format off
          "c X"_ts,
          "deX"_ts,
          "XXX"_ts,
            // clang-format on
        },
        canvas_);
}

using text_area_layout_data = std::tuple<
    terminalpp::extent,            // actual size
    terminalpp::string,            // actual text content
    terminalpp::extent,            // expected preferred size
    munin::text_area::text_index,  // expected caret position
    terminalpp::point              // expected cursor position
    >;

class unjustified_text_areas
  : public testing::TestWithParam<text_area_layout_data>
{
protected:
    unjustified_text_areas()
    {
        auto const &param = GetParam();
        auto const &size = std::get<0>(param);
        auto const &text = std::get<1>(param);
        expected_preferred_size_ = std::get<2>(param);
        expected_caret_position_ = std::get<3>(param);
        expected_cursor_position_ = std::get<4>(param);

        text_area_.set_size(size);
        text_area_.insert_text(text);
    }

    munin::text_area text_area_;
    terminalpp::extent expected_preferred_size_;
    munin::text_area::text_index expected_caret_position_;
    terminalpp::point expected_cursor_position_;
};

TEST_P(unjustified_text_areas, have_a_preferred_size_related_to_text_content)
{
    ASSERT_EQ(expected_preferred_size_, text_area_.get_preferred_size());
};

TEST_P(unjustified_text_areas, have_a_specific_caret_position_after_insertion)
{
    ASSERT_EQ(expected_caret_position_, text_area_.get_caret_position());
}

TEST_P(unjustified_text_areas, have_a_specific_cursor_position_after_insertion)
{
    ASSERT_EQ(expected_cursor_position_, text_area_.get_cursor_position());
}

INSTANTIATE_TEST_SUITE_P(
    unjustified_text_areas_behave,
    unjustified_text_areas,
    ValuesIn({
        // Default position (nothing was inserted)
        text_area_layout_data{{3, 4}, ""_ts,        {3, 1}, 0, {0, 0}},

        // Insertions that do not require flow (manual newlines only)
        text_area_layout_data{{3, 4}, "a"_ts,       {3, 1}, 1, {1, 0}},
        text_area_layout_data{{3, 4}, "ab"_ts,      {3, 1}, 2, {2, 0}},
        text_area_layout_data{{3, 4}, "a\nb"_ts,    {3, 2}, 3, {1, 1}},
        text_area_layout_data{{3, 4}, "ab\n"_ts,    {3, 2}, 3, {0, 1}},
        text_area_layout_data{{3, 4}, "ab\nc"_ts,   {3, 2}, 4, {1, 1}},

        // Insertions that require flow (had an automatic split)
        text_area_layout_data{{3, 4}, "abc"_ts,     {3, 2}, 3, {0, 1}},
        text_area_layout_data{{3, 4}, "abcd"_ts,    {3, 2}, 4, {1, 1}},
        text_area_layout_data{{3, 4}, "abcde"_ts,   {3, 2}, 5, {2, 1}},
        text_area_layout_data{{3, 4}, "abcdef"_ts,  {3, 3}, 6, {0, 2}},
        text_area_layout_data{{3, 4}, "abcdefg"_ts, {3, 3}, 7, {1, 2}},

        // Insertions that have an explicit newline on the boundary
        text_area_layout_data{{3, 4}, "abc\n",      {3, 2}, 4, {0, 1}},
}));

TEST_F(
    a_new_text_area,
    does_not_move_the_caret_when_inserting_at_a_specified_index_but_still_inserts_the_text)
{
    text_area_.set_size({2, 2});

    bool cursor_position_changed = false;
    text_area_.on_cursor_position_changed.connect(
        [&cursor_position_changed]() { cursor_position_changed = true; });

    bool preferred_size_changed = false;
    text_area_.on_preferred_size_changed.connect(
        [&preferred_size_changed]() { preferred_size_changed = true; });

    std::vector<terminalpp::rectangle> redraw_regions;

    text_area_.on_redraw.connect(append_regions_to_container(redraw_regions));

    text_area_.insert_text("a"_ts, 0);

    ASSERT_TRUE(preferred_size_changed);
    ASSERT_EQ(terminalpp::extent(2, 1), text_area_.get_preferred_size());

    ASSERT_FALSE(cursor_position_changed);
    ASSERT_EQ(terminalpp::point(0, 0), text_area_.get_cursor_position());

    ASSERT_EQ(0, text_area_.get_caret_position());

    ASSERT_FALSE(redraw_regions.empty());

    fill_canvas({3, 3});
    munin::render_surface surface{canvas_};

    for (auto const &region : redraw_regions)
    {
        text_area_.draw(surface, region);
    }

    assert_similar_canvas_block(
        {
            // clang-format off
          "a X"_ts,
          "  X"_ts,
          "XXX"_ts,
            // clang-format on
        },
        canvas_);
}

TEST(
    shared_text_areas, keep_independent_layouts_and_carets_on_the_same_document)
{
    auto doc = munin::make_multiline_text_document("abcd\nef"_ts);
    munin::text_area narrow(doc), wide(doc);
    narrow.set_size({2, 5});
    wide.set_size({6, 5});
    narrow.set_caret_position(5);
    wide.set_caret_position(3);
    EXPECT_EQ(narrow.get_cursor_position(), (terminalpp::point{0, 2}));
    EXPECT_EQ(wide.get_cursor_position(), (terminalpp::point{3, 0}));
    narrow.set_cursor_position({0, 2});
    EXPECT_EQ(narrow.get_caret_position(), 5);
    narrow.insert_text("x\n"_ts, 5);
    EXPECT_EQ(wide.get_text(), "abcd\nx\nef"_ts);
    EXPECT_EQ(wide.get_caret_position(), 3);
    EXPECT_EQ(wide.get_preferred_size().height_, 3);
    doc->clear();
    EXPECT_EQ(narrow.get_caret_position(), 0);
    EXPECT_EQ(wide.get_cursor_position(), terminalpp::point{});
    EXPECT_EQ(narrow.get_preferred_size().height_, 1);
}

TEST(shared_text_areas, reject_a_missing_document)
{
    EXPECT_THROW(munin::text_area(nullptr), std::invalid_argument);
}

TEST(shared_text_areas, keep_single_line_input_constraints_separate)
{
    EXPECT_THROW(
        munin::text_area{munin::make_text_document()}, std::invalid_argument);
    EXPECT_THROW(
        munin::make_edit_from_document(munin::make_multiline_text_document()),
        std::invalid_argument);
}

TEST(
    shared_text_areas,
    advance_only_the_initiating_view_and_release_detached_views)
{
    auto doc = munin::make_multiline_text_document("abcd"_ts);
    munin::text_area remaining(doc);
    remaining.set_size({3, 2});
    remaining.set_caret_position(4);
    {
        munin::text_area typing(doc);
        typing.set_size({2, 3});
        typing.set_caret_position(1);
        typing.insert_text("x\n"_ts);
        EXPECT_EQ(typing.get_caret_position(), 3);
        EXPECT_EQ(typing.get_cursor_position(), (terminalpp::point{0, 1}));
        EXPECT_EQ(remaining.get_caret_position(), 4);
        EXPECT_EQ(remaining.get_cursor_position(), (terminalpp::point{1, 1}));
    }
    doc->backspace(3);
    EXPECT_EQ(remaining.get_text(), "axbcd"_ts);
    remaining.set_size({0, 0});
    remaining.set_size({1, 1});
    EXPECT_EQ(remaining.get_cursor_position(), (terminalpp::point{0, 4}));
}

TEST(
    shared_text_areas,
    keep_an_insertion_before_a_wrapped_newline_at_the_same_visual_location)
{
    auto doc = munin::make_multiline_text_document("ab\nc"_ts);
    munin::text_area editor(doc);
    editor.set_size({2, 3});
    editor.set_caret_position(2);
    EXPECT_EQ(editor.get_cursor_position(), (terminalpp::point{0, 1}));
    editor.set_cursor_position({0, 1});
    EXPECT_EQ(editor.get_caret_position(), 3);
    editor.set_size({4, 3});
    EXPECT_EQ(editor.get_cursor_position(), (terminalpp::point{0, 1}));
    editor.set_caret_position(2);
    EXPECT_EQ(editor.get_cursor_position(), (terminalpp::point{2, 0}));
    editor.insert_text("!"_ts);
    EXPECT_EQ(editor.get_text(), "ab!\nc"_ts);
    EXPECT_EQ(editor.get_caret_position(), 3);
}
TEST(shared_text_areas, keep_long_histories_current_across_local_edits)
{
    auto doc = munin::make_multiline_text_document();
    munin::text_area a(doc), b(doc);
    a.set_size({4, 3});
    b.set_size({12, 4});
    for (int i = 0; i < 500; ++i) doc->append("abcdefgh\n"_ts);
    EXPECT_EQ(1001, a.get_preferred_size().height_);
    EXPECT_EQ(501, b.get_preferred_size().height_);
    auto old = doc->snapshot();
    doc->insert(2250, "X\n"_ts);
    EXPECT_EQ(1002, a.get_preferred_size().height_);
    doc->erase(2251);
    EXPECT_EQ(1002, a.get_preferred_size().height_);
    doc->backspace(2251);
    EXPECT_EQ(old->content_, a.get_text());
    EXPECT_EQ(501, b.get_preferred_size().height_);
}

TEST(a_multiline_layout, reads_only_new_cells_on_append)
{
    munin::detail::text_layout layout;
    int reads = 0;
    auto read = [&](int) {
        ++reads;
        return terminalpp::element{'x'};
    };
    layout.rebuild(10000, 10, read);
    reads = 0;
    layout.splice(10000, 0, 3, 10003, 10, read);
    EXPECT_EQ(3, reads);
    EXPECT_EQ(1001, layout.height());
}
TEST(shared_text_areas, local_edits_match_complete_reflow_at_every_boundary)
{
    for (int width : {0, 1, 2, 3, 6})
    {
        for (int p = 0; p <= 8; ++p)
        {
            auto doc = munin::make_multiline_text_document("ab\ncde\nf"_ts);
            munin::text_area area(doc);
            area.set_size({width, 10});
            auto check = [&] {
                munin::text_area fresh(doc);
                fresh.set_size({width, 10});
                ASSERT_EQ(
                    fresh.get_preferred_size(), area.get_preferred_size());
                for (int i = 0; i <= area.get_length(); ++i)
                {
                    area.set_caret_position(i);
                    fresh.set_caret_position(i);
                    EXPECT_EQ(
                        fresh.get_cursor_position(),
                        area.get_cursor_position());
                }
            };
            doc->insert(p, "x\ny"_ts);
            check();
            doc->erase(p + 1);
            check();
            doc->erase(p + 2);
            check();
        }
    }
}
TEST(
    shared_text_areas, rebind_even_equal_content_and_detach_only_the_raw_setter)
{
    auto first = munin::make_multiline_text_document("one");
    auto next = munin::make_multiline_text_document("one");
    auto area = munin::make_text_area_from_document(first);
    auto peer = munin::make_text_area_from_document(next);
    EXPECT_EQ(area, (area | munin::with_text_document{next}));
    EXPECT_THROW(area->set_text_document(nullptr), std::invalid_argument);
    EXPECT_THROW(
        area->set_text_document(munin::make_text_document()),
        std::invalid_argument);
    next->append(" two");
    EXPECT_EQ("one two"_ts, area->get_text());
    area->set_text("private");
    area->insert_text("!"_ts);
    EXPECT_EQ("!private"_ts, area->get_text());
    EXPECT_EQ("one two"_ts, peer->get_text());
    EXPECT_EQ("one"_ts, first->snapshot()->content_);
}
TEST(shared_text_areas, recover_when_an_earlier_observer_interrupts_delivery)
{
    auto doc = munin::make_multiline_text_document("a\nb\nc");
    auto observer =
        doc->observe([] { throw std::runtime_error("interrupted"); });
    munin::text_area area(doc);
    area.set_size({4, 4});
    EXPECT_THROW(doc->replace("abc"), std::runtime_error);
    observer.disconnect();
    doc->append("d");
    EXPECT_EQ(2, area.get_preferred_size().height_);
    area.set_caret_position(4);
    EXPECT_EQ((terminalpp::point{0, 1}), area.get_cursor_position());
}
TEST(shared_text_areas, draw_current_cells_during_earlier_observer_delivery)
{
    auto doc = munin::make_multiline_text_document("ab\ncd");
    terminalpp::canvas canvas({4, 2});
    munin::render_surface surface(canvas);
    std::shared_ptr<munin::text_area> area;
    auto observer = doc->observe([&] {
        area->draw(
            surface,
            {
                {},
                {4, 2}
        });
    });
    area = munin::make_text_area_from_document(doc);
    area->set_size({4, 2});
    doc->replace("wxyz!");
    EXPECT_EQ(terminalpp::glyph('!'), canvas[0][1].glyph_);
}
