#include <gtest/gtest.h>
#include <munin/button.hpp>
#include <munin/event_context.hpp>
#include <munin/mouse_event.hpp>
#include <munin/value_model.hpp>
#include <terminalpp/virtual_key.hpp>

using namespace terminalpp::literals;

TEST(a_live_button, shares_text_independently_of_focus_and_clicks)
{
    auto text = munin::make_model(" A "_ts);
    auto first = munin::make_button_from_model(text);
    auto second = munin::make_button("") | munin::with_model(text);
    int clicks = 0;
    first->on_click.connect([&] { ++clicks; });
    second->on_click.connect([&] { ++clicks; });
    first->set_focus();
    EXPECT_EQ("A", first->to_json()["name"]);
    auto size = first->get_preferred_size();
    text->set(" Longer "_ts);
    EXPECT_GT(first->get_preferred_size().width_, size.width_);
    EXPECT_EQ("Longer", first->to_json()["name"]);
    EXPECT_EQ("Longer", second->to_json()["name"]);
    EXPECT_TRUE(first->has_focus());
    EXPECT_FALSE(second->has_focus());
    EXPECT_EQ(0, clicks);

    munin::event_context context;
    first->event(terminalpp::virtual_key{terminalpp::vk::enter}, context);
    EXPECT_EQ(1, clicks);
    second->event(
        munin::mouse_event{
            .action_ = munin::mouse_event_type::button_down,
            .button_ = terminalpp::mouse::button::left},
        context);
    EXPECT_EQ(2, clicks);
}

TEST(a_live_button, replacing_equal_text_detaches_only_one_view)
{
    auto text = munin::make_model("OK"_ts);
    auto first = munin::make_button_from_model(text);
    auto second = munin::make_button_from_model(text);
    first->set_text("OK");
    text->set("Cancel"_ts);
    EXPECT_EQ("OK", first->to_json()["name"]);
    EXPECT_EQ("Cancel", second->to_json()["name"]);
    first->set_text({});
    EXPECT_EQ("", first->to_json()["name"]);
}
