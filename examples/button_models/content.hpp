#pragma once
#include <munin/button.hpp>
#include <munin/grid_layout.hpp>
#include <munin/toggle_button.hpp>
#include <munin/value_model.hpp>
#include <munin/view.hpp>

#include <functional>
#include <utility>

// ==========================================================================
// MAKE_CONTENT
// ==========================================================================
inline auto make_content(std::function<void()> quit)
{
    using namespace terminalpp::literals;
    auto checked = munin::make_model(false);
    auto label = munin::make_model("Set"_ts);
    auto accept = [checked, label](bool next) {
        checked->set(next);
        label->set(next ? "Clear"_ts : "Set"_ts);
    };

    auto first = munin::make_toggle_button_from_model(checked);
    auto second = munin::make_toggle_button() | munin::with_model(checked);
    first->on_toggle_requested.connect(accept);
    second->on_toggle_requested.connect(accept);

    return munin::view(
        munin::make_grid_layout({4, 1}),
        first,
        second,
        munin::make_button_from_model(label)
            | munin::on_click(
                [checked, accept] { accept(!*checked->snapshot()); }),
        munin::make_button("Quit") | munin::on_click(std::move(quit)));
}
