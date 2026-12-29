#pragma once
#include "munin/composite_component.hpp"
#include "munin/model.hpp"

namespace munin {

//* =========================================================================
/// \brief A class that implements a clickable button
//* =========================================================================
class MUNIN_EXPORT toggle_button : public munin::composite_component
{
public:
    //* =====================================================================
    /// \brief Constructor
    //* =====================================================================
    explicit toggle_button(bool checked = false);

    //* =====================================================================
    /// \brief Destructor
    //* =====================================================================
    ~toggle_button() override;

    //* =====================================================================
    /// \brief Replace the model with local state and resume automatic toggling,
    /// even when the value is unchanged.
    //* =====================================================================
    void set_toggle_state(bool checked);

    //* =====================================================================
    /// \fn on_state_changed
    /// An event that fires when the toggle state of the button changes.
    //* =====================================================================
    boost::signals2::signal<void(bool)> on_state_changed;

    //* =====================================================================
    /// \brief Request the proposed state when activated with an external
    /// model. The owner accepts by publishing the value or ignores the request.
    /// Model updates never emit requests.
    //* =====================================================================
    boost::signals2::signal<void(bool)> on_toggle_requested;

protected:
    //* =====================================================================
    /// \brief Bind the primary presentation model.
    //* =====================================================================
    void do_set_model(std::shared_ptr<model_base const> source) override;

    //* =====================================================================
    /// \brief Called by event().  Derived classes must override this
    /// function in order to handle events in a custom manner.
    //* =====================================================================
    void do_event(std::any const &event, event_context &context) override;

    //* =====================================================================
    /// \brief Called by to_json().  Derived classes must override this
    /// function in order to add additional data about their implementation
    /// in a custom manner.
    //* =====================================================================
    [[nodiscard]] nlohmann::json do_to_json() const override;

private:
    struct impl;
    std::unique_ptr<impl> pimpl_;
};

//* =========================================================================
/// \brief Creates a new button
//* =========================================================================
MUNIN_EXPORT
std::shared_ptr<toggle_button> make_toggle_button(bool checked = false);

//* =========================================================================
/// \brief Create a toggle_button following a non-null bool model.
//* =========================================================================
MUNIN_EXPORT
std::shared_ptr<toggle_button> make_toggle_button_from_model(
    std::shared_ptr<model<bool> const> source);

}  // namespace munin
