#include "assert_similar.hpp"
#include "redraw.hpp"

#include <gtest/gtest.h>
#include <munin/render_surface.hpp>
#include <munin/titled_frame.hpp>
#include <munin/value_model.hpp>
using namespace terminalpp::literals;

TEST(a_live_titled_frame, restores_the_beam_after_the_title_shrinks)
{
    auto source = munin::make_model("title"_ts);
    auto frame = munin::make_titled_frame("") | munin::with_model(source);
    frame->set_size({11, 3});
    terminalpp::canvas canvas({11, 3});
    munin::render_surface surface{canvas};
    frame->draw(surface, {{}, frame->get_size()});
    EXPECT_EQ("title", frame->to_json()["title"]);
    EXPECT_EQ(terminalpp::element('e'), canvas[7][0]);
    std::vector<terminalpp::rectangle> dirty;
    frame->on_redraw.connect(append_regions_to_container(dirty));
    source->set("X"_ts);
    for (auto const &region : dirty) frame->draw(surface, region);
    EXPECT_EQ("X", frame->to_json()["title"]);
    assert_similar_canvas_block(
        {
            R"(\U256D\U2500 X \U2500\U2500\U2500\U2500\U2500\U256E)"_ets
    },
        canvas,
        {{0, 0}, {11, 1}});
    dirty.clear();
    source->set(""_ts);
    for (auto const &region : dirty) frame->draw(surface, region);
    EXPECT_EQ("", frame->to_json()["title"]);
    assert_similar_canvas_block(
        {
            R"(\U256D\U2500  \U2500\U2500\U2500\U2500\U2500\U2500\U256E)"_ets
    },
        canvas,
        {{0, 0}, {11, 1}});
}
