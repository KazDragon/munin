#include <gtest/gtest.h>
#include <munin/framed_component.hpp>
#include <munin/image.hpp>
#include <munin/solid_frame.hpp>

TEST(a_framed_component, reports_attributes_as_json)
{
    auto framed_component = munin::make_framed_component(
        munin::make_solid_frame(), munin::make_image("image"));

    auto json = framed_component->to_json();
    ASSERT_EQ("framed_component", json["type"]);
    ASSERT_EQ("solid_frame", json["frame"]["type"]);
    ASSERT_EQ("image", json["component"]["type"]);
    ASSERT_EQ("framed_layout", json["layout"]["type"]);
}

#include <munin/edit.hpp>
#include <munin/view.hpp>
TEST(a_framed_component, exposes_nested_controls_and_propagates_cursor_changes)
{
    auto field = munin::make_edit();
    field->set_id("field");
    auto frame = munin::make_framed_component(
        munin::make_solid_frame(), munin::rows(field));
    frame->set_size({10, 3});
    frame->set_focus();
    int changes = 0;
    frame->on_cursor_position_changed.connect([&] { ++changes; });
    field->insert_text("x");
    EXPECT_GT(changes, 0);
    EXPECT_EQ(frame->get_cursor_position(), terminalpp::point(2, 1));
    EXPECT_EQ(
        frame->to_json()
            .at("subcomponents")
            .at(0)
            .at("subcomponents")
            .at(0)
            .at("id"),
        "field");
}
