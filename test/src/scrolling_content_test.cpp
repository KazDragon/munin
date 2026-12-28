#include "assert_similar.hpp"

#include <gtest/gtest.h>
#include <munin/bounded_range.hpp>
#include <munin/edit.hpp>
#include <munin/event_context.hpp>
#include <munin/render_surface.hpp>
#include <munin/table.hpp>
#include <munin/value_model.hpp>
#include <munin/view.hpp>
#include <munin/wrapped_text.hpp>
#include <terminalpp/virtual_key.hpp>
using namespace terminalpp::literals;
namespace {
using paragraphs = std::vector<std::string>;
using records = std::vector<munin::table::row>;
void check(
    munin::component &view, std::vector<terminalpp::string> const &expected)
{
    ASSERT_EQ(view.get_size().height_, expected.size());
    terminalpp::canvas canvas(view.get_size());
    munin::render_surface surface(canvas);
    view.draw(surface, {{}, view.get_size()});
    assert_similar_canvas_block(expected, canvas);
}
void press(munin::component &view, terminalpp::vk key)
{
    munin::event_context context;
    view.event(terminalpp::virtual_key{key}, context);
}

TEST(live_readers, keep_independent_passages_while_typing)
{
    auto source = munin::make_model(paragraphs{"abcdefgh"});
    auto a = std::make_shared<munin::wrapped_text>();
    auto b = std::make_shared<munin::wrapped_text>();
    auto edit = munin::make_edit();
    edit->insert_text("draft"_ts);
    auto group = munin::columns(a, b, edit);
    a->set_size({2, 1});
    b->set_size({4, 2});
    a->set_model(source);
    b->set_model(source);
    a->set_focus();
    press(*a, terminalpp::vk::cursor_down);
    edit->set_focus();
    ASSERT_TRUE(a->scrollable());
    ASSERT_FALSE(b->scrollable());
    ASSERT_FALSE(a->has_focus());
    ASSERT_EQ(b->get_size(), (terminalpp::extent{4, 2}));
    ASSERT_TRUE(edit->has_focus());
    auto caret = edit->get_caret_position();
    std::vector<bool> narrow, wide;
    a->on_scrollable_changed.connect([&](bool v) { narrow.push_back(v); });
    b->on_scrollable_changed.connect([&](bool v) { wide.push_back(v); });
    source->set({"abcdefgh", "ijkl"});
    ASSERT_TRUE(edit->has_focus());
    check(*a, {"cd"_ts});
    check(*b, {"abcd"_ts, "efgh"_ts});
    source->set({"x"});
    check(*a, {"x "_ts});
    check(*b, {"x   "_ts, "    "_ts});
    EXPECT_EQ(narrow, std::vector<bool>{false});
    EXPECT_EQ(wide, (std::vector<bool>{true, false}));
    EXPECT_TRUE(edit->has_focus());
    EXPECT_EQ(edit->get_caret_position(), caret);
    EXPECT_EQ(edit->get_text(), "draft"_ts);
}

TEST(live_paragraphs, synchronise_immediately)
{
    munin::wrapped_text reader;
    reader.set_size({2, 1});
    reader.set_model(munin::make_model(paragraphs{"ab"}));
    check(reader, {"ab"_ts});
}

TEST(live_paragraphs, distinguish_append_from_replacement_and_equal_detachment)
{
    auto source = munin::make_model(paragraphs{"abcdef"});
    auto reader = munin::make_wrapped_text_from_model(source);
    reader->set_size({2, 1});
    reader->set_focus();
    press(*reader, terminalpp::vk::cursor_down);
    source->set({"abcdef", "g"});
    check(*reader, {"cd"_ts});
    source->set({"uvwxyz", "g", "h"});
    check(*reader, {"uv"_ts});
    press(*reader, terminalpp::vk::cursor_down);
    auto other = munin::make_model(paragraphs{"uvwxyz", "g", "h"});
    int redraws = 0;
    reader->on_redraw.connect([&](auto const &) { ++redraws; });
    reader->set_model(other);
    source->set({});
    EXPECT_THROW(
        reader->set_model(munin::make_model(1)), std::invalid_argument);
    EXPECT_THROW(reader->set_model(nullptr), std::invalid_argument);
    EXPECT_EQ(redraws, 0);
    check(*reader, {"wx"_ts});
    other->set({"1234"});
    check(*reader, {"12"_ts});
    press(*reader, terminalpp::vk::cursor_down);
    reader->set_content({"1234"});
    other->set({});
    check(*reader, {"34"_ts});
    reader->set_content({"1234", "5"});
    check(*reader, {"12"_ts});
}

TEST(live_rows, preserve_the_record_when_an_append_changes_column_widths)
{
    auto source = munin::make_model(
        records{
            {"abcd", "1"},
            {"xy",   "2"}
    });
    auto t = munin::make_table_from_model("A", "B", source);
    t->set_size({6, 2});
    t->set_focus();
    press(*t, terminalpp::vk::end);
    t->lose_focus();
    source->set({
        {"abcd", "1"  },
        {"xy",   "2"  },
        {"z",    "123"}
    });
    check(*t, {"A  B  "_ts, "xy 2  "_ts});
    source->set({
        {"abcd", "1"},
        {"xy",   "2"}
    });
    check(*t, {"A    B"_ts, "abcd 1"_ts});
    t->set_rows({
        {"abcd", "1"},
        {"xy",   "2"}
    });
    source->set({});
    EXPECT_TRUE(t->scrollable());
}

TEST(a_reader_range, moves_the_anchor_and_preserves_it_through_fit)
{
    munin::wrapped_text reader;
    auto range = reader.get_vertical_range();
    reader.set_content({"abcdefgh"});
    reader.set_size({2, 1});
    EXPECT_EQ(*range->snapshot(), (munin::range_state{0, 1, 4}));
    int redraws = 0;
    reader.on_redraw.connect([&](auto const &) { ++redraws; });
    range->set_offset(2);
    EXPECT_EQ(redraws, 1);
    check(reader, {"ef"_ts});
    reader.set_size({8, 1});
    EXPECT_EQ(*range->snapshot(), (munin::range_state{0, 1, 1}));
    reader.set_size({0, 0});
    reader.set_size({3, 1});
    check(reader, {"def"_ts});
    reader.set_size({2, 1});
    check(reader, {"ef"_ts});
    reader.set_focus();
    press(reader, terminalpp::vk::end);
    EXPECT_EQ(range->snapshot()->offset, 3);
    reader.set_size({8, 1});
    press(reader, terminalpp::vk::home);
    reader.set_size({2, 1});
    check(reader, {"ab"_ts});
}

TEST(a_reader_range, excludes_the_heading_and_tracks_keyboard_navigation)
{
    munin::table t{"A", "B"};
    auto range = t.get_vertical_range();
    t.set_rows({
        {"a", "1"},
        {"b", "2"},
        {"c", "3"}
    });
    t.set_size({3, 1});
    EXPECT_EQ(*range->snapshot(), (munin::range_state{0, 0, 3}));
    EXPECT_FALSE(t.scrollable());
    t.set_size({3, 3});
    t.set_focus();
    press(t, terminalpp::vk::pgdn);
    EXPECT_EQ(*range->snapshot(), (munin::range_state{1, 2, 3}));
    t.set_rows({});
    EXPECT_EQ(*range->snapshot(), (munin::range_state{0, 2, 0}));
}

TEST(live_rows, update_unfocused_tables_and_clear_only_invalid_cells)
{
    auto source = munin::make_model(
        records{
            {"a", "1"}
    });
    auto small = munin::make_table_from_model("A", "B", source);
    auto large =
        std::make_shared<munin::table>("C", "D") | munin::with_model(source);
    small->set_size({3, 2});
    large->set_size({5, 3});
    std::vector<bool> changes;
    small->on_scrollable_changed.connect([&](bool v) {
        EXPECT_EQ(v, small->scrollable());
        changes.push_back(v);
    });
    terminalpp::canvas canvas({3, 2});
    munin::render_surface surface(canvas);
    small->draw(
        surface,
        {
            {},
            {3, 2}
    });
    source->set({
        {"a", "1"},
        {"b", "2"}
    });
    check(*large, {"C   D"_ts, "a   1"_ts, "b   2"_ts});
    EXPECT_FALSE(large->scrollable());
    source->set({
        {"x", "3"},
        {"y", "4"}
    });
    auto range = large->get_vertical_range();
    large.reset();
    source->set({});
    range->set({1, 1, 4});
    small->draw(
        surface,
        {
            {2, 1},
            {1, 1}
    });
    assert_similar_canvas_block({"A B"_ts, "a  "_ts}, canvas);
    small->draw(
        surface,
        {
            {},
            {3, 2}
    });
    assert_similar_canvas_block({"A B"_ts, "   "_ts}, canvas);
    EXPECT_EQ(changes, (std::vector<bool>{true, false}));
    small->set_focus();
    EXPECT_FALSE(small->has_focus());
}

TEST(
    live_paragraphs,
    rebind_to_longer_content_resets_and_shrinking_erases_old_cells)
{
    auto old = munin::make_model(paragraphs{"abcdef"});
    auto reader = munin::make_wrapped_text_from_model(old);
    reader->set_size({2, 2});
    reader->get_vertical_range()->set_offset(1);
    auto next = munin::make_model(paragraphs{"abcdef", "g"});
    reader->set_model(next);
    check(*reader, {"ab"_ts, "cd"_ts});
    terminalpp::canvas canvas({2, 2});
    munin::render_surface surface(canvas);
    reader->draw(
        surface,
        {
            {},
            {2, 2}
    });
    next->set({"x"});
    reader->draw(
        surface,
        {
            {1, 0},
            {1, 2}
    });
    assert_similar_canvas_block({"a "_ts, "c "_ts}, canvas);
    reader->draw(
        surface,
        {
            {},
            {2, 2}
    });
    assert_similar_canvas_block({"x "_ts, "  "_ts}, canvas);
}

TEST(a_reader_subclass, retains_legacy_extension_points)
{
    class reader final : public munin::scrolling_lines
    {
    public:
        using scrolling_lines::reset_content;
        void layout_lines(std::size_t) override
        {
            header_ = "H"_ts;
            lines_.push_back(
                line{
                    source_position{0, 0},
                    "a"_ts
            });
            lines_.push_back(
                line{
                    source_position{1, 0},
                    "b"_ts
            });
        }
        bool focus_when_fitting() const override
        {
            return true;
        }
    };
    reader view;
    view.set_size({1, 2});
    view.set_focus();
    press(view, terminalpp::vk::end);
    check(view, {"H"_ts, "b"_ts});
    view.reset_content();
    check(view, {"H"_ts, "a"_ts});
    auto content = &munin::wrapped_text::set_content;
    auto rows = &munin::table::set_rows;
    munin::wrapped_text text;
    munin::table table{"A", "B"};
    (text.*content)({});
    (table.*rows)({});
}
}  // namespace
