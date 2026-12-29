#include "munin/toggle_button.hpp"

#include "munin/constant_model.hpp"
#include "munin/detail/model_binding.hpp"
#include "munin/filled_box.hpp"
#include "munin/framed_component.hpp"
#include "munin/grid_layout.hpp"
#include "munin/solid_frame.hpp"

#include <terminalpp/mouse.hpp>
#include <terminalpp/virtual_key.hpp>

#include <memory>

namespace munin {

// ==========================================================================
// TOGGLE_BUTTON::IMPL
// ==========================================================================
struct toggle_button::impl
{
    impl(toggle_button &self, bool checked)
      : self_(self),
        previous_(checked),
        state_(make_constant_model(checked), [this] { refresh(); }),
        fill_(make_fill([this](render_surface &) -> terminalpp::element {
            return *state_.snapshot() ? 'X' : ' ';
        }))
    {
    }

    void refresh()
    {
        auto const checked = *state_.snapshot();
        if (checked == previous_) return;
        previous_ = checked;
        self_.on_state_changed(checked);
        self_.on_redraw({
            {fill_->get_position(), fill_->get_size()}
        });
    }

    void activate()
    {
        auto const next = !*state_.snapshot();
        if (external_)
            self_.on_toggle_requested(next);
        else
            self_.set_toggle_state(next);
    }

    toggle_button &self_;
    bool previous_;
    bool external_ = false;
    detail::model_binding<bool> state_;
    std::shared_ptr<component> fill_;
};

// ==========================================================================
// CONSTRUCTOR
// ==========================================================================
toggle_button::toggle_button(bool checked)
  : pimpl_(std::make_unique<impl>(*this, checked))
{
    set_layout(make_grid_layout({1, 1}));
    add_component(make_framed_component(make_solid_frame(), pimpl_->fill_));
}

// ==========================================================================
// DESTRUCTOR
// ==========================================================================
toggle_button::~toggle_button() = default;

// ==========================================================================
// SET_TOGGLE_STATE
// ==========================================================================
void toggle_button::set_toggle_state(bool checked)
{
    pimpl_->state_.bind_without_refresh(make_constant_model(checked));
    pimpl_->external_ = false;
    pimpl_->refresh();
}

// ==========================================================================
// DO_SET_MODEL
// ==========================================================================
void toggle_button::do_set_model(std::shared_ptr<model_base const> source)
{
    pimpl_->state_.bind_without_refresh(std::move(source));
    pimpl_->external_ = true;
    pimpl_->refresh();
}

// ==========================================================================
// DO_EVENT
// ==========================================================================
void toggle_button::do_event(std::any const &ev, event_context & /*context*/)
{
    if (auto const *mouse_event = std::any_cast<terminalpp::mouse::event>(&ev);
        mouse_event != nullptr)
    {
        if (mouse_event->action_
            == terminalpp::mouse::event_type::left_button_down)
        {
            pimpl_->activate();
        }
    }
    else if (
        auto const *vk = std::any_cast<terminalpp::virtual_key>(&ev);
        vk != nullptr)
    {
        if (vk->key == terminalpp::vk::enter
            || vk->key == terminalpp::vk::space)
        {
            pimpl_->activate();
        }
    }
}

// ==========================================================================
// DO_TO_JSON
// ==========================================================================
nlohmann::json toggle_button::do_to_json() const
{
    static auto const patch = R"([
        { "op": "replace", "path": "/type", "value": "toggle_button" }
    ])"_json;

    auto json = composite_component::do_to_json().patch(patch);
    json["state"] = *pimpl_->state_.snapshot();

    return json;
}

// ==========================================================================
// MAKE_BUTTON
// ==========================================================================
std::shared_ptr<toggle_button> make_toggle_button(bool checked)
{
    return std::make_shared<toggle_button>(checked);
}

// ==========================================================================
// MAKE_TOGGLE_BUTTON_FROM_MODEL
// ==========================================================================
std::shared_ptr<toggle_button> make_toggle_button_from_model(
    std::shared_ptr<model<bool> const> source)
{
    return make_toggle_button() | with_model(std::move(source));
}

}  // namespace munin
