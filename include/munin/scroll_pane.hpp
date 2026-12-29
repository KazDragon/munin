#pragma once
#include "munin/framed_component.hpp"
#include "munin/viewport.hpp"

#include <memory>

namespace munin {

//* =========================================================================
/// \brief A component that wraps another component in a frame,
/// and implements scroll bars that track the visible section of the
/// component.
//* =========================================================================
class MUNIN_EXPORT scroll_pane : public framed_component
{
public:
    /// Resolve vertical scrolling through a logical content position.
    void set_vertical_anchor(std::unique_ptr<viewport::vertical_anchor> anchor);
    /// Access this view's vertical scrolling state.
    [[nodiscard]] std::shared_ptr<bounded_range> get_vertical_range() const;
    /// Replace the vertical binding and synchronise immediately.
    void set_vertical_range(std::shared_ptr<bounded_range> range);

    /// Access this view's horizontal scrolling state.
    [[nodiscard]] std::shared_ptr<bounded_range> get_horizontal_range() const;
    /// Replace the horizontal binding and synchronise immediately.
    void set_horizontal_range(std::shared_ptr<bounded_range> range);

    //* =====================================================================
    /// \brief Constructor
    //* =====================================================================
    explicit scroll_pane(std::shared_ptr<component> const &inner_component);

    //* =====================================================================
    /// \brief Constructor
    //* =====================================================================
    scroll_pane(
        std::shared_ptr<component> const &inner_component,
        std::unique_ptr<viewport::resize_strategy> viewport_resize_strategy);

    //* =====================================================================
    /// \brief Destructor
    //* =====================================================================
    ~scroll_pane() override;

    //* =====================================================================
    /// \brief Sets the attribute of the elements when the inner component
    /// has focus.
    //* =====================================================================
    void set_highlight_attribute(terminalpp::attribute const &attr);

    //* =====================================================================
    /// \brief Sets the attribute of the elements when the inner component
    /// does not have focus.
    //* =====================================================================
    void set_lowlight_attribute(terminalpp::attribute const &attr);

private:
    scroll_pane(
        std::shared_ptr<component> const &frame,
        std::shared_ptr<component> const &viewport,
        std::shared_ptr<component> const &inner_component);

    struct impl;
    std::unique_ptr<impl> pimpl_;
};

//* =========================================================================
/// \brief Makes a new scroll pane around a given component.
//* =========================================================================
MUNIN_EXPORT
std::shared_ptr<scroll_pane> make_scroll_pane(
    std::shared_ptr<component> const &inner_component);

//* =========================================================================
/// \brief Makes a new scroll around a given component with the specified
/// resize strategy.
//* =========================================================================
MUNIN_EXPORT
std::shared_ptr<scroll_pane> make_scroll_pane(
    std::shared_ptr<component> const &inner_component,
    std::unique_ptr<viewport::resize_strategy> strategy);

/// Create a scroll_pane with explicit horizontal and vertical ranges.
MUNIN_EXPORT std::shared_ptr<scroll_pane> make_scroll_pane_with_ranges(
    std::shared_ptr<component> content,
    std::shared_ptr<bounded_range> horizontal,
    std::shared_ptr<bounded_range> vertical);
}  // namespace munin
