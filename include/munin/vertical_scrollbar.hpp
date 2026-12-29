#pragma once
#include "munin/basic_component.hpp"
#include "munin/bounded_range.hpp"

#include <terminalpp/element.hpp>

namespace munin {

//* =========================================================================
/// \brief A class that displays a vertical scrollbar that displays the
/// vertical position of e.g. a viewport relative to its underlying
/// component.
//* =========================================================================
class MUNIN_EXPORT vertical_scrollbar : public basic_component
{
public:
    /// Observe a range immediately. Legacy slider setters detach this binding.
    void set_range(std::shared_ptr<bounded_range> range);

    //* =====================================================================
    /// \brief Constructor
    //* =====================================================================
    vertical_scrollbar();

    //* =====================================================================
    /// \brief Destructor
    //* =====================================================================
    ~vertical_scrollbar() override;

    //* =====================================================================
    /// \brief Sets the slider position.
    ///
    /// height is the inclusive maximum offset. For example, a viewport
    /// showing 20 cells out of 50 has offsets from 0 to 30.
    /// If height is zero, then that indicates that the entire underlying
    /// component is in view, and therefore no slider is shown.
    //* =====================================================================
    void set_slider_position(
        terminalpp::coordinate_type y_position,
        terminalpp::coordinate_type height);

    //* =====================================================================
    /// \brief Associates the scrollbar with another component, whose focus
    /// it will track for highlighting.
    //* =====================================================================
    void highlight_on_focus(
        std::shared_ptr<component> const &associated_component);

    //* =====================================================================
    /// \brief Sets the lowlight attribute.  This is the attribute shown
    /// when there is no associated component, or the associated component
    /// does not have focus.
    //* =====================================================================
    void set_lowlight_attribute(
        terminalpp::attribute const &lowlight_attribute);

    //* =====================================================================
    /// \brief Sets the highlight attribute.  This is the attribute hsown
    /// when there an associated component has focus.
    //* =====================================================================
    void set_highlight_attribute(
        terminalpp::attribute const &highlight_attribute);

    //* =====================================================================
    /// \brief Connect to this signal to receive notifications when a scroll
    /// left instruction was received (e.g. by clicking above the slider).
    //* =====================================================================
    boost::signals2::signal<void()> on_scroll_up;  // NOLINT

    //* =====================================================================
    /// \brief Connect to this signal to receive notifications when a scroll
    /// right instruction was received (e.g. by clicking below the slider).
    //* =====================================================================
    boost::signals2::signal<void()> on_scroll_down;  // NOLINT

protected:
    //* =====================================================================
    /// \brief Returns whether the scrollbar can receive keyboard focus.
    //* =====================================================================
    [[nodiscard]] bool do_can_receive_focus() const override;

    //* =====================================================================
    /// \brief Called by set_size().  Derived classes must override this
    /// function in order to set the size of the component in a custom
    /// manner.
    //* =====================================================================
    void do_set_size(terminalpp::extent const &size) override;

    //* =====================================================================
    /// \brief Called by get_preferred_size().  Derived classes must override
    /// this function in order to get the size of the component in a custom
    /// manner.
    //* =====================================================================
    [[nodiscard]] terminalpp::extent do_get_preferred_size() const override;

    //* =====================================================================
    /// \brief Called by draw().  Derived classes must override this function
    /// in order to draw onto the passed context.  A component must only draw
    /// the part of itself specified by the region.
    ///
    /// \param surface the surface on which the component should draw itself.
    /// \param region the region relative to this component's origin that
    /// should be drawn.
    //* =====================================================================
    void do_draw(render_surface &surface, terminalpp::rectangle const &region)
        const override;

    //* =====================================================================
    /// \brief Called by event().  Derived classes must override this
    /// function in order to handle events in a custom manner.
    //* =====================================================================
    void do_event(std::any const &event, event_context &context) override;

    //* =====================================================================
    /// \brief Called by to_json().  Derived classes must override this
    /// function in order to represent their state in JSON.
    //* =====================================================================
    [[nodiscard]] nlohmann::json do_to_json() const override;

private:
    struct impl;
    std::unique_ptr<impl> pimpl_;
};

MUNIN_EXPORT
std::shared_ptr<vertical_scrollbar> make_vertical_scrollbar();

/// Create a scrollbar following a shared range.
MUNIN_EXPORT std::shared_ptr<vertical_scrollbar>
make_vertical_scrollbar_with_range(std::shared_ptr<bounded_range> range);
}  // namespace munin
