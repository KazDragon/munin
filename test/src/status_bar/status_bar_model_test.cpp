#include "assert_similar.hpp"
#include "mock/animator.hpp"

#include <gtest/gtest.h>
#include <munin/compass_layout.hpp>
#include <munin/edit.hpp>
#include <munin/render_surface.hpp>
#include <munin/status_bar.hpp>
#include <munin/value_model.hpp>
#include <munin/view.hpp>
using namespace terminalpp::literals;
using namespace std::chrono_literals;

TEST(a_live_status_bar, restarts_an_equal_message_without_disturbing_the_editor)
{
    auto animator = make_mock_animator();
    auto now = std::chrono::steady_clock::time_point{};
    ON_CALL(*animator, do_now()).WillByDefault([&] { return now; });
    auto source = munin::make_model("Hello"_ts);
    auto bar = munin::make_status_bar(*animator) | munin::with_model(source);
    auto edit = munin::make_edit();
    auto page = munin::view(
        munin::make_compass_layout(),
        bar,
        munin::compass_layout::heading::south,
        edit);
    page->set_size({5, 3});
    edit->set_focus();
    edit->set_text("go w"_ts);
    edit->set_caret_position(2);
    terminalpp::canvas canvas({5, 1});
    munin::render_surface surface{canvas};
    bool dirty = true;
    bar->on_redraw.connect([&](auto const &) { dirty = true; });
    auto paint = [&](terminalpp::string const &expected) {
        ASSERT_TRUE(dirty);
        dirty = false;
        bar->draw(surface, {{}, bar->get_size()});
        assert_similar_canvas_block({expected}, canvas);
    };
    paint("Hello"_ts);
    now += 5s;
    animator->redraw_components();
    paint("llo  "_ts);
    source->set("Hello"_ts);
    paint("Hello"_ts);
    now += 4999ms;
    animator->redraw_components();
    EXPECT_FALSE(dirty);
    now += 1ms;
    animator->redraw_components();
    paint("llo  "_ts);
    source->set(""_ts);
    EXPECT_EQ(3, edit->get_size().height_);
    bar->set_message("Fixed");
    source->set("Other"_ts);
    EXPECT_EQ("Fixed", bar->to_json()["name"]);
    EXPECT_TRUE(edit->has_focus());
    EXPECT_EQ("go w"_ts, edit->get_text());
    EXPECT_EQ(2, edit->get_caret_position());
}

TEST(a_live_status_bar, schedules_the_next_frame_during_synchronous_repaint)
{
    auto animator = make_mock_animator();
    auto now = std::chrono::steady_clock::time_point{};
    ON_CALL(*animator, do_now()).WillByDefault([&] { return now; });
    auto source = munin::make_model("abcdef"_ts);
    auto bar = munin::make_status_bar(*animator) | munin::with_model(source);
    bar->set_size({6, 1});
    terminalpp::canvas canvas({6, 1});
    munin::render_surface surface{canvas};
    auto paint = [&] { bar->draw(surface, {{}, bar->get_size()}); };
    bar->on_redraw.connect([&](auto const &) { paint(); });
    paint();
    now += 5s;
    animator->redraw_components();
    assert_similar_canvas_block({"cdef  "_ts}, canvas);
    now += 30ms;
    animator->redraw_components();
    assert_similar_canvas_block({"      "_ts}, canvas);
}
