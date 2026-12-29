#include "assert_similar.hpp"
#include "redraw.hpp"

#include <gtest/gtest.h>
#include <munin/grid_layout.hpp>
#include <munin/image.hpp>
#include <munin/render_surface.hpp>
#include <munin/value_model.hpp>
#include <munin/view.hpp>
using namespace terminalpp::literals;

TEST(
    a_live_image,
    invalidates_the_old_and_new_bounds_and_releases_preferred_space)
{
    using rows = std::vector<terminalpp::string>;
    auto source = munin::make_model(rows{"abcdef", "ghijkl", "mnopqr"});
    auto image = munin::make_image('.') | munin::with_model(source);
    auto parent = munin::view(munin::make_grid_layout({1, 1}), image);
    parent->set_size({6, 3});
    int changes = 0;
    parent->on_preferred_size_changed.connect([&] { ++changes; });
    image->set_size({6, 3});
    terminalpp::canvas canvas({6, 3});
    munin::render_surface surface{canvas};
    image->draw(surface, {{}, image->get_size()});
    assert_similar_canvas_block(
        {"abcdef"_ts, "ghijkl"_ts, "mnopqr"_ts}, canvas);
    std::vector<terminalpp::rectangle> regions;
    image->on_redraw.connect(append_regions_to_container(regions));
    source->set({"X"});
    EXPECT_EQ(1, changes);
    EXPECT_EQ(terminalpp::extent(1, 1), parent->get_preferred_size());
    for (auto const &region : regions) image->draw(surface, region);
    assert_similar_canvas_block(
        {"......"_ts, "..X..."_ts, "......"_ts}, canvas);
    image->set_content("X");
    source->set({"Ignored"});
    EXPECT_EQ("X", image->to_json()["name"]);
    image->set_model(source);
    source->set({""});
    EXPECT_EQ(terminalpp::extent(0, 0), image->get_preferred_size());
    EXPECT_EQ(0, image->to_json()["content"]["size"]);
    image->set_content();
    source->set({"Ignored"});
    EXPECT_EQ(terminalpp::extent(0, 0), image->get_preferred_size());
}

TEST(a_clipped_image, clears_every_visible_cell_when_it_shrinks)
{
    auto source =
        munin::make_model(std::vector<terminalpp::string>{"abcdefgh"});
    auto image = munin::make_image_from_model(source);
    image->set_size({4, 1});
    terminalpp::canvas canvas({4, 1});
    munin::render_surface surface{canvas};
    image->draw(surface, {{}, image->get_size()});
    std::vector<terminalpp::rectangle> regions;
    image->on_redraw.connect(append_regions_to_container(regions));
    source->set({});
    ASSERT_EQ(1U, regions.size());
    ASSERT_EQ(terminalpp::rectangle({0, 0}, {4, 1}), regions.front());
    image->draw(surface, regions.front());
    assert_similar_canvas_block({"    "_ts}, canvas);
}
