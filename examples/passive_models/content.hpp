#pragma once
#include <munin/button.hpp>
#include <munin/compass_layout.hpp>
#include <munin/framed_component.hpp>
#include <munin/image.hpp>
#include <munin/status_bar.hpp>
#include <munin/titled_frame.hpp>
#include <munin/value_model.hpp>
#include <munin/view.hpp>

#include <functional>
#include <utility>

// ==========================================================================
// MAKE_CONTENT
// ==========================================================================
inline auto make_content(munin::animator &animator, std::function<void()> quit)
{
    using namespace terminalpp::literals;
    using heading = munin::compass_layout::heading;
    auto message = munin::make_model("Ready"_ts);
    auto content =
        munin::make_model(munin::image_content{"Choose Work or Done"});
    auto rule = munin::make_model(terminalpp::element('-'));

    return munin::view(
        munin::make_compass_layout(),
        munin::rows(
            munin::make_fill_from_model(rule),
            munin::aligned(
                munin::make_button(" OK ") | munin::on_click(std::move(quit)),
                munin::alignment_hrvb),
            munin::make_status_bar_from_model(animator, message)),
        heading::south,

        munin::centred(munin::make_button(" Work ") | munin::on_click([=] {
                           content->set({"Active", "......"});
                           rule->set('=');
                           message->set("Working"_ts);
                       })),
        heading::west,

        munin::make_framed_component(
            munin::make_titled_frame_from_model(message),
            munin::make_image() | munin::with_model(content)),
        heading::centre,

        munin::centred(munin::make_button(" Done ") | munin::on_click([=] {
                           content->set({"OK"});
                           rule->set('-');
                           message->set("Done"_ts);
                       })),
        heading::east);
}
