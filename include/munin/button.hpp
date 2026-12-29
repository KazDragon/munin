#pragma once
#include "munin/composite_component.hpp"
#include "munin/model.hpp"

#include <terminalpp/string.hpp>

#include <functional>

namespace munin {

//* =========================================================================
/// \brief A class that implements a clickable button
//* =========================================================================
class MUNIN_EXPORT button : public munin::composite_component
{
public:
    //* =====================================================================
    /// \brief Constructor
    //* =====================================================================
    explicit button(terminalpp::string text);

    boost::signals2::signal<void()> on_click;

    //* =====================================================================
    /// \brief Destructor
    //* =====================================================================
    ~button() override;

    //* =====================================================================
    /// \brief Replace the label with fixed text, releasing any live binding.
    //* =====================================================================
    void set_text(terminalpp::string const &text);

protected:
    //* =====================================================================
    /// \brief Bind the primary presentation model.
    //* =====================================================================
    void do_set_model(std::shared_ptr<model_base const> source) override;

    //* =====================================================================
    /// \brief Called by event() with dispatch context. Derived classes must
    /// override this function in order to handle events in a custom manner.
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
std::shared_ptr<button> make_button(terminalpp::string const &text);

//* =========================================================================
/// \brief Create a button following a non-null terminalpp::string model.
//* =========================================================================
MUNIN_EXPORT
std::shared_ptr<button> make_button_from_model(
    std::shared_ptr<model<terminalpp::string> const> source);

/// \brief Connect a click handler and preserve the concrete button pointer.
struct on_click
{
    std::function<void()> handler_;

    template <typename Button>
    friend std::shared_ptr<Button> operator|(
        std::shared_ptr<Button> const &component, on_click const &action)
    {
        component->on_click.connect(action.handler_);
        return component;
    }
};

}  // namespace munin
