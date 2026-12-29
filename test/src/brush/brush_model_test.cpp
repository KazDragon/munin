#include "assert_similar.hpp"
#include "fill_canvas.hpp"

#include <gtest/gtest.h>
#include <munin/brush.hpp>
#include <munin/render_surface.hpp>
#include <munin/value_model.hpp>
#include <terminalpp/canvas.hpp>

#include <stdexcept>

using namespace terminalpp::literals;
namespace {
using rows = std::vector<terminalpp::string>;

TEST(a_legacy_brush_subclass, retains_value_overloads_and_virtual_dispatch)
{
    struct derived : munin::brush
    {
        using brush::brush;
        bool do_can_receive_focus() const override
        {
            return true;
        }
    };
    derived brush{};
    brush.set_focus();
    EXPECT_TRUE(brush.has_focus());
    std::shared_ptr<munin::brush> (*factory)(terminalpp::string) =
        &munin::make_brush;
    void (munin::brush::*replace)(rows const &) = &munin::brush::set_pattern;
    auto other = factory("legacy");
    ((*other).*replace)({"one"_ts, "two"_ts});
    EXPECT_EQ(terminalpp::extent(3, 2), other->get_preferred_size());
    brush.set_pattern("plain");
    EXPECT_EQ(terminalpp::extent(5, 1), brush.get_preferred_size());
}

class custom_source final : public munin::model<rows>
{
public:
    snapshot_type current = std::make_shared<rows>(rows{"AB"_ts});
    mutable boost::signals2::signal<void()> changed;
    bool reject_subscription = false;
    mutable int reads = 0;

private:
    snapshot_type do_snapshot() const override
    {
        ++reads;
        return current;
    }
    boost::signals2::connection do_observe(
        observer_type callback) const override
    {
        if (reject_subscription)
            throw std::runtime_error("subscription failed");
        return changed.connect(std::move(callback));
    }
};

TEST(a_bound_brush, keeps_its_subscription_when_the_replacement_throws)
{
    auto original = munin::make_model(rows{"first"_ts});
    auto brush = munin::make_brush_from_model(original);
    auto replacement = std::make_shared<custom_source>();
    replacement->reject_subscription = true;
    int redraws = 0;
    brush->on_redraw.connect([&](auto const &) { ++redraws; });

    EXPECT_THROW(brush->set_model(replacement), std::runtime_error);
    EXPECT_EQ(0, replacement->reads);
    EXPECT_EQ(0, redraws);
    EXPECT_EQ("first", brush->to_json()["pattern"]["content"][0]);
    original->set({"next"_ts});
    EXPECT_EQ(1, redraws);
    EXPECT_EQ("next", brush->to_json()["pattern"]["content"][0]);
}

TEST(a_bound_brush, finishes_redrawing_before_a_nested_value_is_published)
{
    auto source = munin::make_model(rows{"initial"_ts});
    auto brush = munin::make_brush_from_model(source);
    std::vector<std::string> seen;
    brush->on_preferred_size_changed.connect([&] {
        if (source->snapshot()->front() == "first"_ts)
            source->set({"second"_ts});
    });
    brush->on_redraw.connect([&](auto const &) {
        seen.push_back(
            brush->to_json()["pattern"]["content"][0].get<std::string>());
    });

    source->set({"first"_ts});
    EXPECT_EQ((std::vector<std::string>{"first", "second"}), seen);
}

TEST(two_unfocused_brushes, follow_until_one_replaces_an_equal_pattern)
{
    auto source = munin::make_model(rows{"AB"_ts});
    auto first = munin::make_brush_from_model(source);
    auto second = munin::make_brush() | munin::with_model(source)
                | munin::with_id("second");
    EXPECT_EQ(terminalpp::extent(2, 1), first->get_preferred_size());
    source->set({"X"_ts});
    EXPECT_EQ("X", first->to_json()["pattern"]["content"][0]);
    EXPECT_EQ("X", second->to_json()["pattern"]["content"][0]);
    std::string signals;
    first->on_preferred_size_changed.connect([&] { signals += 's'; });
    first->on_redraw.connect([&](auto const &) { signals += 'r'; });
    first->set_pattern("X"_ts);
    source->set({"Y"_ts, "YZ"_ts});
    EXPECT_EQ("sr", signals);
    EXPECT_EQ("X", first->to_json()["pattern"]["content"][0]);
    EXPECT_EQ(terminalpp::extent(2, 2), second->get_preferred_size());
    second->set_pattern();
    source->set({"Z"_ts});
    EXPECT_EQ(" ", second->to_json()["pattern"]["content"][0]);
}

TEST(a_stack_brush, owns_exactly_one_subscription_until_replaced_or_destroyed)
{
    auto source = std::make_shared<custom_source>();
    std::weak_ptr<custom_source> weak = source;
    {
        munin::brush brush;
        brush.set_model(source);
        brush.set_model(source);
        EXPECT_EQ(0, source->reads);
        EXPECT_EQ(1U, source->changed.num_slots());
        EXPECT_THROW(brush.set_model(nullptr), std::invalid_argument);
        int calls = 0;
        brush.on_redraw.connect([&](auto const &) { ++calls; });
        source->current = std::make_shared<rows>(rows{"XYZ"_ts});
        source->changed();
        EXPECT_EQ(1, calls);
        source.reset();
        EXPECT_FALSE(weak.expired());
        EXPECT_EQ(terminalpp::extent(3, 1), brush.get_preferred_size());
        source = weak.lock();
    }
    ASSERT_TRUE(source);
    EXPECT_EQ(0U, source->changed.num_slots());
    source->changed();
}

TEST(a_live_brush, tiles_styled_and_empty_rows_inside_the_requested_region)
{
    auto source = munin::make_model(rows{" "_ts});
    auto brush = munin::make_brush_from_model(source);
    brush->set_size({5, 4});
    terminalpp::canvas canvas({5, 4});
    fill_canvas(canvas, '-');
    munin::render_surface surface{canvas};
    source->set({R"(\[1X\[2Y)"_ets, ""_ts});
    brush->draw(
        surface,
        {
            {1, 1},
            {3, 3}
    });
    assert_similar_canvas_block(
        {"-----"_ts,
         "-   -"_ts,
         "-"_ts + R"(\[2Y\[1X\[2Y)"_ets + "-"_ts,
         "-   -"_ts},
        canvas);
    source->set({});
    brush->draw(surface, {{}, brush->get_size()});
    EXPECT_EQ(terminalpp::extent(1, 1), brush->get_preferred_size());
    assert_similar_canvas_block(rows(4, "     "_ts), canvas);
}
}  // namespace
