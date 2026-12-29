#pragma once
#include <munin/button.hpp>
#include <munin/compass_layout.hpp>
#include <munin/detail/slider.hpp>
#include <munin/grid_layout.hpp>
#include <munin/image.hpp>
#include <munin/scroll_pane.hpp>
#include <munin/view.hpp>
#include <terminalpp/mouse.hpp>

#include <functional>
#include <string>
#include <vector>

// Ordinary framed components forward border clicks to the inner component.
// This example uses the vertical track to page through the document.
class document_pane final : public munin::scroll_pane
{
public:
    using scroll_pane::scroll_pane;

private:
    void do_event(std::any const &event, munin::event_context &context) override
    {
        auto const *mouse = std::any_cast<terminalpp::mouse::event>(&event);
        if (mouse
            && mouse->action_ == terminalpp::mouse::event_type::left_button_down
            && mouse->position_.x_ == get_size().width_ - 1)
        {
            auto range = get_vertical_range();
            auto state = range->snapshot();
            auto const row = mouse->position_.y_ - 1;
            auto const page = state->visible_span;
            auto const marker = munin::detail::slider_position(*state, page);
            if (marker && row >= 0 && row < page && row != *marker)
                range->set_offset(
                    state->offset + (row < *marker ? -page : page));
            return;
        }
        scroll_pane::do_event(event, context);
    }
};

inline auto make_document()
{
    std::vector<terminalpp::string> lines;
    for (int line = 1; line <= 200; ++line)
        lines.emplace_back("Line " + std::to_string(line));
    return std::make_shared<document_pane>(munin::make_image(std::move(lines)));
}

inline auto make_content(
    std::shared_ptr<document_pane> const &pane, std::function<void()> quit)
{
    using heading = munin::compass_layout::heading;
    auto range = pane->get_vertical_range();
    auto controls = munin::view(
        munin::make_grid_layout({3, 1}),
        munin::make_button("Top")
            | munin::on_click([range] { range->set_offset(0); }),
        munin::make_button("Bottom") | munin::on_click([range] {
            range->set_offset(range->snapshot()->maximum_offset());
        }),
        munin::make_button("Quit") | munin::on_click(std::move(quit)));
    return munin::view(
        munin::make_compass_layout(),
        controls,
        heading::south,
        pane,
        heading::centre);
}
