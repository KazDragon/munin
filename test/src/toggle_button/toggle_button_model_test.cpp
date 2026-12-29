#include <gtest/gtest.h>
#include <munin/event_context.hpp>
#include <munin/render_surface.hpp>
#include <munin/toggle_button.hpp>
#include <munin/value_model.hpp>
#include <terminalpp/mouse.hpp>
#include <terminalpp/virtual_key.hpp>

TEST(
    a_live_toggle_button,
    shares_outcomes_but_only_requests_changes_on_activation)
{
    auto state = munin::make_model(true);
    auto first = munin::make_toggle_button_from_model(state);
    auto second = munin::make_toggle_button() | munin::with_model(state);
    EXPECT_EQ(true, first->to_json()["state"]);
    EXPECT_EQ(true, second->to_json()["state"]);
    std::vector<bool> requests;
    std::vector<bool> changes;
    first->on_toggle_requested.connect([&](bool next) {
        requests.push_back(next);
        state->set(next);
    });
    second->on_toggle_requested.connect([](bool) { ADD_FAILURE(); });
    second->on_state_changed.connect([&](bool next) {
        EXPECT_EQ(next, second->to_json()["state"]);
        changes.push_back(next);
    });
    second->set_size({3, 3});
    int redraws = 0;
    second->on_redraw.connect([&](auto const &) { ++redraws; });
    state->set(false);
    state->set(false);
    EXPECT_TRUE(requests.empty());
    EXPECT_EQ(1, redraws);
    EXPECT_EQ(false, first->to_json()["state"]);
    EXPECT_EQ(false, second->to_json()["state"]);

    munin::event_context context;
    first->event(terminalpp::virtual_key{terminalpp::vk::space}, context);
    terminalpp::canvas canvas({3, 3});
    munin::render_surface surface(canvas);
    second->draw(
        surface,
        {
            {},
            {3, 3}
    });
    EXPECT_EQ('X', canvas[1][1]);
    first->event(
        terminalpp::mouse::event{
            terminalpp::mouse::event_type::left_button_down},
        context);
    EXPECT_EQ((std::vector<bool>{true, false}), requests);
    EXPECT_EQ((std::vector<bool>{false, true, false}), changes);
    EXPECT_FALSE(*state->snapshot());
}

TEST(a_live_toggle_button, preserves_repeated_requests_until_the_owner_accepts)
{
    auto state = munin::make_model(false);
    auto button = munin::make_toggle_button_from_model(state);
    EXPECT_THROW(
        button->set_model(munin::make_model(1)), std::invalid_argument);
    int requests = 0;
    button->on_toggle_requested.connect([&](bool next) {
        EXPECT_TRUE(next);
        ++requests;
    });
    munin::event_context context;
    auto enter = terminalpp::virtual_key{terminalpp::vk::enter};
    button->event(enter, context);
    button->event(enter, context);
    EXPECT_EQ(2, requests);
    EXPECT_EQ(false, button->to_json()["state"]);

    button->set_toggle_state(false);
    state->set(true);
    EXPECT_EQ(false, button->to_json()["state"]);
    button->event(enter, context);
    EXPECT_EQ(true, button->to_json()["state"]);
    EXPECT_EQ(2, requests);
}
