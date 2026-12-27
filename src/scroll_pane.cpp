#include "munin/scroll_pane.hpp"

#include "munin/scroll_frame.hpp"
#include "munin/viewport.hpp"

#include <memory>

namespace munin {

// ==========================================================================
// SCROLL_PANE::IMPLEMENTATION STRUCTURE
// ==========================================================================
struct scroll_pane::impl
{
    std::shared_ptr<scroll_frame> frame_;
    std::shared_ptr<viewport> viewport_;
};

// ==========================================================================
// CONSTRUCTOR
// ==========================================================================
scroll_pane::scroll_pane(std::shared_ptr<component> const &inner_component)
  : scroll_pane(
        make_scroll_frame(), make_viewport(inner_component), inner_component)
{
}

// ==========================================================================
// CONSTRUCTOR
// ==========================================================================
scroll_pane::scroll_pane(
    std::shared_ptr<component> const &inner_component,
    std::unique_ptr<viewport::resize_strategy> viewport_resize_strategy)
  : scroll_pane(
        make_scroll_frame(),
        make_viewport(inner_component, std::move(viewport_resize_strategy)),
        inner_component)
{
}

// ==========================================================================
// CONSTRUCTOR
// ==========================================================================
scroll_pane::scroll_pane(
    std::shared_ptr<component> const &inner_frame,
    std::shared_ptr<component> const &inner_viewport,  // NOLINT
    std::shared_ptr<component> const &inner_component)
  : framed_component(
        std::static_pointer_cast<frame>(inner_frame),
        std::static_pointer_cast<viewport>(inner_viewport)),
    pimpl_(std::make_unique<impl>())
{
    pimpl_->frame_ = std::static_pointer_cast<scroll_frame>(inner_frame);
    pimpl_->viewport_ = std::static_pointer_cast<viewport>(inner_viewport);

    pimpl_->frame_->set_horizontal_range(get_horizontal_range());
    pimpl_->frame_->set_vertical_range(get_vertical_range());
}

// ==========================================================================
// DESTRUCTOR
// ==========================================================================
scroll_pane::~scroll_pane() = default;

// ==========================================================================
// SET_HIGHLIGHT_ATTRIBUTE
// ==========================================================================
void scroll_pane::set_highlight_attribute(terminalpp::attribute const &attr)
{
    pimpl_->frame_->set_highlight_attribute(attr);
}

// ==========================================================================
// SET_LOWLIGHT_ATTRIBUTE
// ==========================================================================
void scroll_pane::set_lowlight_attribute(terminalpp::attribute const &attr)
{
    pimpl_->frame_->set_lowlight_attribute(attr);
}

// ==========================================================================
// MAKE_SCROLL_PANE
// ==========================================================================
std::shared_ptr<scroll_pane> make_scroll_pane(
    std::shared_ptr<component> const &inner_component)
{
    return std::make_shared<scroll_pane>(inner_component);
}

// ==========================================================================
// MAKE_SCROLL_PANE
// ==========================================================================
std::shared_ptr<scroll_pane> make_scroll_pane(
    std::shared_ptr<component> const &inner_component,
    std::unique_ptr<viewport::resize_strategy> strategy)
{
    return std::make_shared<scroll_pane>(inner_component, std::move(strategy));
}

// ==========================================================================
// SET_VERTICAL_ANCHOR
// ==========================================================================
void scroll_pane::set_vertical_anchor(
    std::unique_ptr<viewport::vertical_anchor> anchor)
{
    pimpl_->viewport_->set_vertical_anchor(std::move(anchor));
}

std::shared_ptr<bounded_range> scroll_pane::get_horizontal_range() const
{
    return pimpl_->viewport_->get_horizontal_range();
}

void scroll_pane::set_horizontal_range(std::shared_ptr<bounded_range> range)
{
    pimpl_->viewport_->set_horizontal_range(range);
    pimpl_->frame_->set_horizontal_range(std::move(range));
}
std::shared_ptr<bounded_range> scroll_pane::get_vertical_range() const
{
    return pimpl_->viewport_->get_vertical_range();
}

void scroll_pane::set_vertical_range(std::shared_ptr<bounded_range> range)
{
    pimpl_->viewport_->set_vertical_range(range);
    pimpl_->frame_->set_vertical_range(std::move(range));
}
std::shared_ptr<scroll_pane> make_scroll_pane_with_ranges(
    std::shared_ptr<component> content,
    std::shared_ptr<bounded_range> horizontal,
    std::shared_ptr<bounded_range> vertical)
{
    return make_scroll_pane(std::move(content))
         | with_horizontal_range{std::move(horizontal)}
         | with_vertical_range{std::move(vertical)};
}
}  // namespace munin
