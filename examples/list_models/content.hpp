#pragma once
#include <munin/button.hpp>
#include <munin/grid_layout.hpp>
#include <munin/list.hpp>
#include <munin/view.hpp>

#include <functional>
#include <utility>

// ==========================================================================
// MAKE_CONTENT
// ==========================================================================
inline auto make_content(std::function<void()> quit)
{
    using namespace terminalpp::literals;
    using rows = std::vector<terminalpp::string>;
    auto items = munin::make_model(rows{"One"_ts, "Two"_ts, "Three"_ts});
    auto selection = munin::make_model(std::optional<int>{});
    return munin::view(
        munin::make_grid_layout({5, 1}),
        munin::make_list_from_model(items)
            | munin::with_selection_model(selection),
        munin::make_list_from_model(items)
            | munin::with_selection_model(selection),
        munin::make_list() | munin::with_model(items),
        munin::make_button("Resize") | munin::on_click([items] {
            items->set(
                items->snapshot()->size() == 1
                    ? rows{"One"_ts, "Two"_ts, "Three"_ts}
                    : rows{"One"_ts});
        }),
        munin::make_button("Quit") | munin::on_click(std::move(quit)));
}
