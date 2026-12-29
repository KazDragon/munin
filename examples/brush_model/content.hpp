#pragma once
#include <munin/brush.hpp>
#include <munin/button.hpp>
#include <munin/compass_layout.hpp>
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
    using heading = munin::compass_layout::heading;
    auto pattern = munin::make_model(munin::brush_pattern{" "_ts});

    return munin::view(
        munin::make_compass_layout(),

        munin::rows(
            munin::make_fill(R"(\[6\U2500)"_ete),
            munin::aligned(
                munin::make_button(" OK ") | munin::on_click(std::move(quit)),
                munin::alignment_hrvb)),
        heading::south,

        munin::centred(
            munin::make_button(" Red X ")
            | munin::on_click([pattern] { pattern->set({R"(\[1X)"_ets}); })),
        heading::west,

        munin::make_brush() | munin::with_model(pattern),
        heading::centre,

        munin::centred(
            munin::make_button(" Green Y ")
            | munin::on_click([pattern] { pattern->set({R"(\[2Y)"_ets}); })),
        heading::east);
}
