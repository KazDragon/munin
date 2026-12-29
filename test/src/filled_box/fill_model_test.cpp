#include "assert_similar.hpp"

#include <gtest/gtest.h>
#include <munin/filled_box.hpp>
#include <munin/render_surface.hpp>
#include <munin/value_model.hpp>
using namespace terminalpp::literals;

TEST(a_live_fill, replaces_a_surface_function_without_changing_local_dimensions)
{
    auto fill = munin::make_fill(
        [](munin::render_surface &) { return terminalpp::element('!'); });
    fill->set_preferred_size({3, 2});
    fill->set_size({3, 2});
    auto source = munin::make_model(terminalpp::element('#'));
    fill->set_model(source);
    terminalpp::canvas canvas({3, 2});
    munin::render_surface surface{canvas};
    fill->draw(surface, {{}, fill->get_size()});
    assert_similar_canvas_block({"###"_ts, "###"_ts}, canvas);
    int paints = 0;
    fill->on_redraw.connect([&](auto const &regions) {
        ++paints;
        for (auto const &region : regions) fill->draw(surface, region);
    });
    source->set('?');
    EXPECT_EQ(1, paints);
    EXPECT_EQ(terminalpp::extent(3, 2), fill->get_preferred_size());
    assert_similar_canvas_block({"???"_ts, "???"_ts}, canvas);
}
