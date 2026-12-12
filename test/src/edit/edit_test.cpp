#include "assert_similar.hpp"
#include "fill_canvas.hpp"
#include "redraw.hpp"

#include <gtest/gtest.h>
#include <munin/edit.hpp>
#include <munin/event_context.hpp>
#include <munin/render_surface.hpp>
#include <terminalpp/canvas.hpp>
#include <terminalpp/element.hpp>
#include <terminalpp/virtual_key.hpp>

using namespace terminalpp::literals;  // NOLINT
using testing::ValuesIn;

class a_new_edit : public testing::Test
{
protected:
    std::shared_ptr<munin::edit> edit_ = munin::make_edit();
};

TEST_F(a_new_edit, is_a_component)
{
    std::shared_ptr<munin::component> edit = edit_;
}

TEST_F(a_new_edit, has_a_1x1_preferred_size)
{
    // An edit control would always like a space for the cursor.
    ASSERT_EQ(terminalpp::extent(1, 1), edit_->get_preferred_size());
}

TEST_F(a_new_edit, has_its_cursor_enabled)
{
    ASSERT_TRUE(edit_->get_cursor_state());
}

TEST_F(a_new_edit, has_its_cursor_at_home)
{
    ASSERT_EQ(terminalpp::point(0, 0), edit_->get_cursor_position());
}

TEST_F(a_new_edit, has_its_caret_in_the_0_position)
{
    ASSERT_EQ(munin::edit::text_index(0), edit_->get_caret_position());
}

TEST_F(a_new_edit, when_setting_the_caret_position_keeps_it_at_the_0_position)
{
    edit_->set_caret_position(5);
    ASSERT_EQ(munin::edit::text_index(0), edit_->get_caret_position());
}

TEST_F(a_new_edit, draws_blanks)
{
    terminalpp::canvas cvs{
        {4, 3}
    };
    fill_canvas(cvs, 'x');

    edit_->set_position({1, 1});
    edit_->set_size({2, 1});

    munin::render_surface surface{cvs};
    surface.offset_by({1, 1});
    edit_->draw(surface);

    assert_similar_canvas_block(
        {
            // clang-format off
          "xxxx"_ts,
          "x  x"_ts,
          "xxxx"_ts,
            // clang-format on
        },
        cvs);
}

TEST_F(a_new_edit, inserting_text_changes_preferred_size_to_size_of_text)
{
    terminalpp::extent preferred_size;
    edit_->on_preferred_size_changed.connect(
        [&] { preferred_size = edit_->get_preferred_size(); });

    edit_->insert_text("test");

    // The expected preferred size is the length of the text and one extra
    // for the cursor.
    ASSERT_EQ(terminalpp::extent(5, 1), preferred_size);
}

TEST_F(a_new_edit, inserting_text_redraws_changed_text_area)
{
    terminalpp::canvas cvs{
        {4, 3}
    };
    fill_canvas(cvs, 'x');

    edit_->set_position({1, 1});
    edit_->set_size({2, 1});

    munin::render_surface surface{cvs};
    surface.offset_by({1, 1});
    edit_->draw(surface);

    edit_->on_redraw.connect(redraw_component_on_surface(*edit_, surface));

    edit_->insert_text("?!");

    assert_similar_canvas_block(
        {
            // clang-format off
          "xxxx"_ts,
          "x?!x"_ts,
          "xxxx"_ts,
            // clang-format on
        },
        cvs);
}

TEST_F(a_new_edit, draws_inserted_text_cursor_at_end)
{
    terminalpp::canvas cvs{
        {4, 3}
    };
    fill_canvas(cvs, 'x');

    edit_->set_position({1, 1});
    edit_->set_size({2, 1});

    edit_->insert_text("za"_ts);

    ASSERT_EQ(terminalpp::point(1, 0), edit_->get_cursor_position());
    ASSERT_TRUE(edit_->get_cursor_state());
    ASSERT_EQ(munin::edit::text_index(2), edit_->get_caret_position());

    munin::render_surface surface{cvs};
    surface.offset_by({1, 1});
    edit_->draw(surface);

    assert_similar_canvas_block(
        {
            // clang-format off
          "xxxx"_ts,
          "xzax"_ts,
          "xxxx"_ts,
            // clang-format on
        },
        cvs);
}

TEST_F(a_new_edit, draws_set_text_cursor_at_start)
{
    terminalpp::canvas cvs{
        {6, 3}
    };
    fill_canvas(cvs, 'x');

    edit_->set_position({1, 1});
    edit_->set_size({4, 1});

    munin::render_surface surface{cvs};
    surface.offset_by({1, 1});
    edit_->draw(surface);

    edit_->on_redraw.connect(redraw_component_on_surface(*edit_, surface));

    auto preferred_size = terminalpp::extent{};
    edit_->on_preferred_size_changed.connect(
        [&] { preferred_size = edit_->get_preferred_size(); });

    edit_->set_text("tst"_ts);

    // Cursor stays where it was.
    ASSERT_EQ(terminalpp::point(0, 0), edit_->get_cursor_position());
    ASSERT_TRUE(edit_->get_cursor_state());
    ASSERT_EQ(munin::edit::text_index(0), edit_->get_caret_position());

    // Prefer enough space for "tst_" (including cursor).
    auto const expected_preferred_size = terminalpp::extent{4, 1};
    ASSERT_EQ(expected_preferred_size, preferred_size);

    assert_similar_canvas_block(
        {
            // clang-format off
          "xxxxxx"_ts,
          "xtst x"_ts,
          "xxxxxx"_ts,
            // clang-format on
        },
        cvs);
}

namespace {

using keypress_data = std::tuple<
    terminalpp::vk,          // character code
    terminalpp::element,     // representation
    terminalpp::point,       // expected cursor position
    munin::edit::text_index  // expected caret position
    >;

class receiving_keypresses : public testing::TestWithParam<keypress_data>
{
public:
    receiving_keypresses() : cvs_({4, 3}), surface_(cvs_)
    {
        fill_canvas(cvs_, 'x');
        surface_.offset_by({1, 1});

        edit_.on_redraw.connect(redraw_component_on_surface(edit_, surface_));

        edit_.set_position({1, 1});
        edit_.set_size({2, 1});

        edit_.on_redraw({
            {{0, 0}, edit_.get_size()}
        });
    }

protected:
    munin::edit edit_;
    terminalpp::canvas cvs_;
    munin::render_surface surface_;
};

}  // namespace

TEST_P(receiving_keypresses, draws_appropriate_characters_and_moves_the_cursor)
{
    using std::get;

    auto const params = GetParam();
    auto const keypress = get<0>(params);
    auto const expected = get<1>(params);
    auto const cursor_pos = get<2>(params);
    auto const caret_pos = get<3>(params);

    munin::event_context context;
    edit_.event(terminalpp::virtual_key{keypress}, context);

    ASSERT_EQ(cursor_pos, edit_.get_cursor_position());
    ASSERT_EQ(caret_pos, edit_.get_caret_position());

    auto const expected_block = [&expected] {
        std::array block = {
            // clang-format off
        "xxxx"_ts,
        "x? x"_ts,
        "xxxx"_ts,
            // clang-format on
        };
        block[1][1] = expected;
        return block;
    }();

    assert_similar_canvas_block(expected_block, cvs_);
}

INSTANTIATE_TEST_SUITE_P(
    receiving_keypresses_test,
    receiving_keypresses,
    ValuesIn({
        // Keypresses that represent printable characters get converted
        // to text and the cursor moves onward.
        keypress_data{terminalpp::vk::uppercase_t,  'T', {1, 0}, 1},
        keypress_data{terminalpp::vk::lowercase_t,  't', {1, 0}, 1},
        keypress_data{terminalpp::vk::uppercase_z,  'Z', {1, 0}, 1},
        keypress_data{terminalpp::vk::space,        ' ', {1, 0}, 1},
        keypress_data{terminalpp::vk::dollar,       '$', {1, 0}, 1},

        // Newline and control characters do not get converted (so the output
        // remains a space) and the cursor stays in the same location.
        keypress_data{terminalpp::vk::lf,           ' ', {0, 0}, 0},
        keypress_data{terminalpp::vk::cr,           ' ', {0, 0}, 0},
        keypress_data{terminalpp::vk::nul,          ' ', {0, 0}, 0},
        keypress_data{terminalpp::vk::stx,          ' ', {0, 0}, 0},

        // Specially, backspace or DEL do nothing on an empty edit
        keypress_data{terminalpp::vk::bs,           ' ', {0, 0}, 0},
        keypress_data{terminalpp::vk::del,          ' ', {0, 0}, 0},

        // Lastly, for an edit with no characters, the cursor can't be
        // moved with either cursor or other movement keys.
        keypress_data{terminalpp::vk::cursor_up,    ' ', {0, 0}, 0},
        keypress_data{terminalpp::vk::cursor_down,  ' ', {0, 0}, 0},
        keypress_data{terminalpp::vk::cursor_left,  ' ', {0, 0}, 0},
        keypress_data{terminalpp::vk::cursor_right, ' ', {0, 0}, 0},
        keypress_data{terminalpp::vk::home,         ' ', {0, 0}, 0},
        keypress_data{terminalpp::vk::end,          ' ', {0, 0}, 0},
        keypress_data{terminalpp::vk::pgup,         ' ', {0, 0}, 0},
        keypress_data{terminalpp::vk::pgdn,         ' ', {0, 0}, 0},
}));

namespace {
class an_edit_with_a_caret_out_of_view : public a_new_edit
{
public:
    an_edit_with_a_caret_out_of_view()
    {
        edit_->set_size({4, 1});
        edit_->insert_text("testtest"_ts);
        munin::event_context context;
        edit_->event(
            terminalpp::virtual_key{terminalpp::vk::cursor_left}, context);
        edit_->event(
            terminalpp::virtual_key{terminalpp::vk::cursor_left}, context);
        assert(edit_->get_caret_position() == munin::edit::text_index(6));
        assert(edit_->get_cursor_position() == terminalpp::point(3, 0));
    }
};

}  // namespace

TEST_F(
    an_edit_with_a_caret_out_of_view,
    updates_the_cursor_position_when_setting_the_edit_size)
{
    // Because the content is larger than the size and the caret is off
    // the end, the cursor should be moved to match as far right as it can.
    {
        edit_->set_size({6, 1});
        auto const expected_cursor_position = terminalpp::point{5, 0};
        ASSERT_EQ(expected_cursor_position, edit_->get_cursor_position());
    }

    // If we grow the size larger than the content, then the cursor should
    // max out where the caret was.
    {
        edit_->set_size({10, 1});
        auto const expected_cursor_position = terminalpp::point{6, 0};
        ASSERT_EQ(expected_cursor_position, edit_->get_cursor_position());
    }
}

namespace {
class an_edit_with_content : public a_new_edit
{
public:
    an_edit_with_content()
    {
        edit_->set_size({6, 1});
        edit_->insert_text("test"_ts);
    }
};

}  // namespace

TEST_F(an_edit_with_content, updates_the_preferred_size_when_text_is_deleted)
{
    auto preferred_size = terminalpp::extent{};
    edit_->on_preferred_size_changed.connect(
        [&] { preferred_size = edit_->get_preferred_size(); });

    munin::event_context context;
    edit_->event(terminalpp::virtual_key{terminalpp::vk::bs}, context);

    // Prefer enough space for "tes_" (including cursor).
    auto const expected_preferred_size = terminalpp::extent{4, 1};
    ASSERT_EQ(expected_preferred_size, preferred_size);
}

TEST_F(an_edit_with_content, updates_the_cursor_position_when_the_caret_is_set)
{
    auto cursor_position = terminalpp::point{};
    edit_->on_cursor_position_changed.connect(
        [&] { cursor_position = edit_->get_cursor_position(); });

    {
        auto const expected_caret_position = munin::edit::text_index{0};
        auto const expected_cursor_position = terminalpp::point{0, 0};
        edit_->set_caret_position(0);

        ASSERT_EQ(expected_caret_position, edit_->get_caret_position());
        ASSERT_EQ(expected_cursor_position, edit_->get_cursor_position());
    }

    {
        auto const expected_caret_position = munin::edit::text_index{2};
        auto const expected_cursor_position = terminalpp::point{2, 0};
        edit_->set_caret_position(2);

        ASSERT_EQ(expected_caret_position, edit_->get_caret_position());
        ASSERT_EQ(expected_cursor_position, edit_->get_cursor_position());
    }

    {
        // Setting the caret position beyond the bounds of the content should
        // pin it to the right of the content.
        auto const expected_caret_position = munin::edit::text_index{4};
        auto const expected_cursor_position = terminalpp::point{4, 0};
        edit_->set_caret_position(100);

        ASSERT_EQ(expected_caret_position, edit_->get_caret_position());
        ASSERT_EQ(expected_cursor_position, edit_->get_cursor_position());
    }
}

TEST_F(an_edit_with_content, can_have_its_caret_set_to_the_end)
{
    edit_->set_caret_position(edit_->get_length());
    auto const expected_caret_position = munin::edit::text_index{4};

    ASSERT_EQ(expected_caret_position, edit_->get_caret_position());
}

TEST_F(
    an_edit_with_content,
    leaves_the_caret_in_the_same_place_when_text_is_set_longer)
{
    terminalpp::canvas cvs{
        {8, 3}
    };
    fill_canvas(cvs, 'x');

    edit_->set_position({1, 1});

    munin::render_surface surface{cvs};
    surface.offset_by({1, 1});
    edit_->draw(surface);

    edit_->on_redraw.connect(redraw_component_on_surface(*edit_, surface));

    auto preferred_size = terminalpp::extent{};
    edit_->on_preferred_size_changed.connect(
        [&] { preferred_size = edit_->get_preferred_size(); });

    edit_->set_caret_position(edit_->get_length() - 1);
    edit_->set_text("tests"_ts);

    // Cursor stays where it was.
    auto const expected_caret_position = munin::edit::text_index{3};
    ASSERT_EQ(expected_caret_position, edit_->get_caret_position());
    ASSERT_TRUE(edit_->get_cursor_state());

    // Prefer enough space for "tests_" (including cursor).
    auto const expected_preferred_size = terminalpp::extent{6, 1};
    ASSERT_EQ(expected_preferred_size, preferred_size);

    assert_similar_canvas_block(
        {
            // clang-format off
          "xxxxxxxx"_ts,
          "xtests x"_ts,
          "xxxxxxxx"_ts,
            // clang-format on
        },
        cvs);
}

TEST_F(an_edit_with_content, moves_the_caret_left_when_text_is_set_shorter)
{
    terminalpp::canvas cvs{
        {8, 3}
    };
    fill_canvas(cvs, 'x');

    edit_->set_position({1, 1});

    munin::render_surface surface{cvs};
    surface.offset_by({1, 1});
    edit_->draw(
        surface,
        {
            {0, 0},
            {6, 1}
    });

    edit_->on_redraw.connect(redraw_component_on_surface(*edit_, surface));

    auto preferred_size = terminalpp::extent{};
    edit_->on_preferred_size_changed.connect(
        [&] { preferred_size = edit_->get_preferred_size(); });

    edit_->set_caret_position(edit_->get_length());
    edit_->set_text("t"_ts);

    // Cursor goes back to after the t.
    auto const expected_caret_position = munin::edit::text_index{1};
    ASSERT_EQ(expected_caret_position, edit_->get_caret_position());
    ASSERT_TRUE(edit_->get_cursor_state());

    // Prefer enough space for "t_" (including cursor).
    auto const expected_preferred_size = terminalpp::extent{2, 1};
    ASSERT_EQ(expected_preferred_size, preferred_size);

    assert_similar_canvas_block(
        {
            // clang-format off
          "xxxxxxxx"_ts,
          "xt     x"_ts,
          "xxxxxxxx"_ts,
            // clang-format on
        },
        cvs);
}

TEST_F(
    a_new_edit,
    bounded_editor_scrolls_and_requires_explicit_overflow_correction)
{
    munin::event_context context;
    auto field = munin::make_edit(4);
    field->set_size({3, 1});
    int changes = 0, accepted = 0;
    field->on_text_changed.connect([&] { ++changes; });
    field->on_accept.connect([&] { ++accepted; });
    field->insert_text("abcdXY");
    EXPECT_TRUE(field->overflowed());
    EXPECT_EQ(terminalpp::to_string(field->get_text()), "abcd");
    terminalpp::canvas cvs{
        {3, 1}
    };
    munin::render_surface surface{cvs};
    field->draw(surface);
    assert_similar_canvas_block({"cd "_ts}, cvs);
    field->event(terminalpp::virtual_key{terminalpp::vk::bs}, context);
    EXPECT_TRUE(field->overflowed());
    field->event(terminalpp::virtual_key{terminalpp::vk::bs}, context);
    EXPECT_FALSE(field->overflowed());
    field->event(terminalpp::virtual_key{terminalpp::vk::home}, context);
    field->draw(surface);
    assert_similar_canvas_block({"abc"_ts}, cvs);
    field->event(
        terminalpp::virtual_key{
            terminalpp::vk::del, {}, 1, terminalpp::control_sequence{}},
        context);
    EXPECT_EQ(terminalpp::to_string(field->get_text()), "bcd");
    field->event(terminalpp::virtual_key{terminalpp::vk::enter}, context);
    EXPECT_EQ(accepted, 1);
    EXPECT_EQ(changes, 4);
}

TEST_F(a_new_edit, password_only_releases_plaintext_on_submission)
{
    auto field = munin::make_password_edit(5);
    field->set_size({4, 1});
    field->insert_text("hush");
    terminalpp::canvas cvs{
        {4, 1}
    };
    munin::render_surface surface{cvs};
    field->draw(surface);
    assert_similar_canvas_block({"*** "_ts}, cvs);
    EXPECT_EQ(field->to_json().dump().find("hush"), std::string::npos);
    EXPECT_EQ(field->to_json().at("text"), "****");
    EXPECT_EQ(terminalpp::to_string(field->take_secret()), "hush");
    EXPECT_EQ(field->get_length(), 0);
    EXPECT_EQ(field->get_caret_position(), 0);
}

TEST_F(a_new_edit, scrolled_cursor_coordinates_are_relative_to_the_visible_text)
{
    auto field = munin::make_edit(6);
    field->set_size({3, 1});
    field->insert_text("abcdef");
    field->set_cursor_position({1, 0});
    EXPECT_EQ(field->get_caret_position(), 5);
    EXPECT_EQ(field->get_cursor_position(), terminalpp::point(1, 0));
    field->set_size({9, 1});
    EXPECT_EQ(field->get_cursor_position(), terminalpp::point(5, 0));
    field->set_size({1, 1});
    EXPECT_EQ(field->get_cursor_position(), terminalpp::point(0, 0));
}
TEST_F(a_new_edit, a_password_with_excess_input_cannot_release_a_prefix)
{
    auto field = munin::make_password_edit(3);
    field->insert_text("long");
    EXPECT_TRUE(field->overflowed());
    EXPECT_EQ(field->take_secret().size(), 0u);
    EXPECT_TRUE(field->overflowed());
    field->clear();
    EXPECT_FALSE(field->overflowed());
    field->insert_text("new");
    EXPECT_EQ(terminalpp::to_string(field->take_secret()), "new");
}

TEST_F(a_new_edit, password_length_does_not_change_form_layout)
{
    auto password = munin::make_password_edit(72);
    auto const empty = password->get_preferred_size();
    password->insert_text("a long secret");
    EXPECT_EQ(password->get_preferred_size(), empty);
}
