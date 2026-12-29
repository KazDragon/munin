#pragma once
#include "munin/basic_component.hpp"
#include "munin/value_model.hpp"

#include <terminalpp/string.hpp>

#include <optional>
#include <vector>

namespace munin {

//* =========================================================================
/// \brief A class that displays a list of elements.
//* =========================================================================
class MUNIN_EXPORT list : public basic_component
{
public:
    //* =====================================================================
    /// \brief Constructor
    //* =====================================================================
    list();

    //* =====================================================================
    /// \brief Constructor
    //* =====================================================================
    ~list() override;

    //* =====================================================================
    /// \brief Gets the index of the selected item, if such an item exists.
    //* =====================================================================
    [[nodiscard]] std::optional<int> get_selected_item_index() const;

    //* =====================================================================
    /// \brief Selects an item in the list.  If the passed index is not
    /// initialized, then de-selects any selected item.
    //* =====================================================================
    void select_item(std::optional<int> const &index);

    //* =====================================================================
    /// \brief Sets the items in the list.
    //* =====================================================================
    void set_items(std::vector<terminalpp::string> const &items);

    //* =====================================================================
    /// \fn on_item_changed
    /// \brief Connect to this signal to receive notifications when the
    /// selected item has changed.
    //* =====================================================================
    boost::signals2::signal<void()> on_item_changed;

    //* =====================================================================
    /// \brief Share selection requests through a non-null writable model.
    /// Each list keeps a valid index, clamps past the end and clears on
    /// empty data or negative requests. Growing does not restore lost rows.
    /// Only select_item writes to the model, including repeated selections.
    //* =====================================================================
    void set_selection_model(
        std::shared_ptr<value_model<std::optional<int>>> source);

protected:
    void do_set_model(std::shared_ptr<model_base const> source) override;

private:
    //* =====================================================================
    /// \brief Called by get_preferred_size().  Derived classes must override
    /// this function in order to get the size of the component in a custom
    /// manner.
    //* =====================================================================
    [[nodiscard]] terminalpp::extent do_get_preferred_size() const override;

    //* =====================================================================
    /// \brief Called by get_cursor_position().  Derived classes must
    /// override this function in order to return the cursor position in
    /// a custom manner.
    //* =====================================================================
    [[nodiscard]] terminalpp::point do_get_cursor_position() const override;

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
    /// function in order to return their current state as JSON.
    //* =====================================================================
    [[nodiscard]] nlohmann::json do_to_json() const override;

    struct impl;
    std::unique_ptr<impl> pimpl_;
};

//* =========================================================================
/// \brief Returns a newly created list
//* =========================================================================
MUNIN_EXPORT
std::shared_ptr<list> make_list();

//* =========================================================================
/// \brief Create a list following a non-null items model.
//* =========================================================================
MUNIN_EXPORT
std::shared_ptr<list> make_list_from_model(
    std::shared_ptr<model<std::vector<terminalpp::string>> const> source);

/// \brief Bind selection while preserving the concrete list pointer.
struct with_selection_model
{
    template <typename ComponentType>
    friend std::shared_ptr<ComponentType> operator|(
        std::shared_ptr<ComponentType> const &component,
        with_selection_model const &binding)
    {
        component->set_selection_model(binding.source_);
        return component;
    }

    std::shared_ptr<value_model<std::optional<int>>> source_;
};

}  // namespace munin
